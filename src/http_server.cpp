/* http_server.cpp - HTTP and web socket server that hands its requests to the script
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2025 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
*/


#include <algorithm>
#include <atomic>
#include <deque>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <set>
#include <stdexcept>
#include <string>
#include <Poco/AutoPtr.h>
#include <Poco/RefCountedObject.h>
#include <Poco/ThreadPool.h>
#include <Poco/URI.h>
#include <Poco/Net/HTTPServerParams.h>
#include <Poco/Net/HTTPServerRequestImpl.h>
#include <Poco/Net/HTTPServerResponseImpl.h>
#include <Poco/Net/HTTPServerSession.h>
#include <Poco/Net/NetException.h>
#include <Poco/Net/ServerSocket.h>
#include <Poco/Net/TCPServer.h>
#include <Poco/Net/TCPServerConnection.h>
#include <Poco/Net/TCPServerConnectionFactory.h>
#include <Poco/Net/WebSocket.h>
#include <obfuscate.h>
#ifdef _WIN32
	#include <windows.h>
#endif
#include "internet.h"
#include "last_error.h"
#include "nvgt.h"
#include "nvgt_angelscript.h"
#include "pocostuff.h" // angelscript_refcounted
#include "tls.h"

using namespace std;
using namespace Poco;
using namespace Poco::Net;

static void check_header_text(const string& text) {
	for (char c : text) {
		if (c == '\r' || c == '\n' || c == '\0') throw invalid_argument("A header can't contain line breaks or null characters."); // Otherwise text from a client could add headers or a second response.
	}
}

// A request that waits for the answer of the script. The thread of the connection sleeps in wait_for_answer meanwhile, and Poco's objects only exist until it leaves that function.
class http_server_request : public RefCountedObject {
	mutable mutex _mutex;
	condition_variable _changed;
	HTTPServerRequest* _request;
	HTTPServerResponse* _response;
	HTTPRequest _headers;
	URI::QueryParameters _parameters;
	HTTPResponse _answer;
	string _path, _body, _answer_body;
	SocketAddress _client;
	bool _answered = false, _dropped = false, _upgraded = false;
	int _max_payload;
	bool report_over() const { // For what can only be done while the connection waits.
		if (_answered) set_last_error(LAST_ERROR_INVALID_STATE, "the request was already answered");
		else set_last_error(LAST_ERROR_CONNECTION_LOST, "the request can't be answered any more, as response_timeout has passed, the client has gone or the server was stopped");
		return false;
	}
public:
	http_server_request(HTTPServerRequest& request, HTTPServerResponse& response, const string& body, int max_payload) : _request(&request), _response(&response), _headers(request), _body(body), _client(request.clientAddress()), _max_payload(max_payload) {
		URI uri(request.getURI()); // Throws if it isn't valid.
		_path = uri.getPath();
		_parameters = uri.getQueryParameters();
		if (icompare(request.getContentType(), 0, 33, "application/x-www-form-urlencoded") == 0) {
			try {
				URI form;
				form.setRawQuery(body);
				for (const auto& p : form.getQueryParameters()) _parameters.push_back(p);
			} catch (Exception&) {} // The script can still look at the body.
		}
	}
	string get_method() const { return _headers.getMethod(); }
	string get_uri() const { return _headers.getURI(); }
	string get_path() const { return _path; }
	string get_body() const { return _body; }
	SocketAddress get_client_address() const { return _client; }
	string get_header(const string& name, const string& default_value) const { return _headers.get(name, default_value); }
	string get_parameter(const string& name, const string& default_value) const {
		for (const auto& p : _parameters) {
			if (p.first == name) return p.second;
		}
		return default_value;
	}
	bool get_is_web_socket() const { return icompare(_headers.get("Upgrade", ""), "websocket") == 0; }
	bool get_answered() const {
		lock_guard<mutex> lock(_mutex);
		return _answered || !_request;
	}
	bool get_upgraded() const {
		lock_guard<mutex> lock(_mutex);
		return _upgraded;
	}
	void set_header(const string& name, const string& value) {
		check_header_text(name);
		check_header_text(value);
		lock_guard<mutex> lock(_mutex);
		_answer.set(name, value);
	}
	bool respond(const string& body, int status, const string& content_type) {
		if (status < 200 || status > 599) throw invalid_argument("The status must be between 200 and 599.");
		check_header_text(content_type);
		lock_guard<mutex> lock(_mutex);
		if (_answered || !_request) return report_over();
		_answer.setStatusAndReason(HTTPResponse::HTTPStatus(status));
		if (!content_type.empty()) _answer.setContentType(content_type);
		_answer_body = body;
		_answered = true;
		_changed.notify_all();
		return true;
	}
	WebSocket* accept_web_socket() {
		lock_guard<mutex> lock(_mutex);
		if (_answered || !_request) {
			report_over();
			return nullptr;
		}
		try {
			for (const auto& h : _answer) _response->set(h.first, h.second);
			WebSocket socket(*_request, *_response); // Takes the connection away from the HTTP server.
			socket.setMaxPayloadSize(_max_payload);
			_answered = _upgraded = true;
			_changed.notify_all();
			return angelscript_refcounted_factory<WebSocket, const WebSocket&>(socket);
		} catch (Exception& e) {
			set_last_error(e);
			return nullptr; // Not a valid handshake. The script can still send another response.
		}
	}
	// The script has lost its last handle, or the server stops.
	void drop() {
		lock_guard<mutex> lock(_mutex);
		_dropped = true;
		_changed.notify_all();
	}
	void script_release() {
		if (referenceCount() <= 2) drop(); // What remains is the handle of the connection's thread.
		release();
	}
	void wait_for_answer(int timeout) {
		unique_lock<mutex> lock(_mutex);
		_changed.wait_for(lock, chrono::milliseconds(timeout), [this] { return _answered || _dropped; });
		HTTPServerResponse& response = *_response;
		_request = nullptr;
		_response = nullptr;
		if (_upgraded) return;
		if (!_answered) _answer.setStatusAndReason(HTTPResponse::HTTP_SERVICE_UNAVAILABLE);
		lock.unlock(); // The members used from here on are no longer changed, as nothing is accepted without _request, except for headers.
		HTTPResponse answer;
		{
			lock_guard<mutex> copy_lock(_mutex);
			answer = _answer;
		}
		for (const auto& h : answer) response.set(h.first, h.second);
		response.setStatusAndReason(answer.getStatus());
		bool no_body = answer.getStatus() == HTTPResponse::HTTP_NO_CONTENT || answer.getStatus() == HTTPResponse::HTTP_NOT_MODIFIED;
		if (no_body) response.send();
		else if (_headers.getMethod() == HTTPRequest::HTTP_HEAD) {
			response.setContentLength64(_answer_body.size());
			response.send();
		} else response.sendBuffer(_answer_body.data(), _answer_body.size());
	}
};

class http_server : public RefCountedObject {
	class session : public HTTPServerSession {
	public:
		using HTTPServerSession::HTTPServerSession;
		using HTTPServerSession::buffered;
	};
	// Used instead of Poco's HTTPServerConnection, which Windows builds of Poco stop by closing its socket while its thread still uses it. If another socket then gets the same number, that thread waits for the wrong one and stopping the server hangs.
	class connection : public TCPServerConnection {
		http_server& _server;
		HTTPServerParams::Ptr _params;
		bool wait_for_data(session& s, const Timespan& timeout) {
			Timestamp start;
			while (_server.get_running()) {
				if (s.buffered() > 0 || s.socket().poll(Timespan(100000), Socket::SELECT_READ)) return true;
				if (start.elapsed() >= timeout.totalMicroseconds()) return false;
			}
			return false;
		}
		// Closing a connection on which data is still arriving can make the client lose the response, so read some more first.
		void drain() {
			char buffer[8192];
			socket().shutdownSend();
			for (Timestamp start; _server.get_running() && start.elapsed() < 2000000;) {
				if (socket().poll(Timespan(100000), Socket::SELECT_READ) && socket().receiveBytes(buffer, sizeof(buffer)) <= 0) return;
			}
		}
		bool handle_request(session& s) {
			HTTPServerResponseImpl response(s);
			HTTPServerRequestImpl request(response, s, _params);
			response.setDate(Timestamp());
			response.setVersion(request.getVersion());
			response.setKeepAlive(request.getKeepAlive() && s.canKeepAlive());
			bool handled = _server.handle(request, response, socket());
			s.setKeepAlive(response.getKeepAlive() && s.canKeepAlive());
			return handled;
		}
	public:
		connection(const StreamSocket& socket, http_server& server, HTTPServerParams::Ptr params) : TCPServerConnection(socket), _server(server), _params(params) {}
		void run() override {
			if (!_server.add_connection(socket())) return;
			try {
				if (auto* tls = dynamic_cast<tls_socket_impl*>(socket().impl())) tls->handshake(TLS_HANDSHAKE_TIMEOUT, [this] { return _server.get_running(); });
				socket().setSendTimeout(_params->getTimeout());
				session s(socket(), _params);
				bool first = true;
				while ((first || s.getKeepAlive()) && wait_for_data(s, first ? _params->getTimeout() : _params->getKeepAliveTimeout()) && s.hasMoreRequests()) {
					first = false;
					try {
						if (!handle_request(s)) {
							drain();
							break;
						}
					} catch (NoMessageException&) {
						break; // The client has closed the connection.
					} catch (MessageException&) {
						{
							HTTPServerResponseImpl response(s);
							response.setVersion(HTTPMessage::HTTP_1_1);
							refuse(response, HTTPResponse::HTTP_BAD_REQUEST);
						} // Only sent completely once this is destroyed.
						drain();
						break;
					}
				}
			} catch (Exception&) {} // The connection broke, which is nothing unusual for a server.
			_server.remove_connection(socket());
		}
	};
	class connection_factory : public TCPServerConnectionFactory {
		http_server& _server;
		HTTPServerParams::Ptr _params;
	public:
		connection_factory(http_server& server, HTTPServerParams::Ptr params) : _server(server), _params(params) {}
		TCPServerConnection* createConnection(const StreamSocket& socket) override {
			AutoPtr<tls_certificate> certificate(_server.get_certificate());
			if (certificate) return new connection(tls_socket(socket, certificate), _server, _params);
			return new connection(socket, _server, _params);
		}
	};
	mutable mutex _mutex;
	condition_variable _arrived, _finished;
	deque<AutoPtr<http_server_request>> _queue;
	set<http_server_request*> _active; // Everything whose thread is waiting, whether the script has it already or not.
	set<StreamSocket> _connections; // Those the server has to end when it stops.
	unique_ptr<ThreadPool> _pool;
	unique_ptr<TCPServer> _server;
	SocketAddress _address;
	AutoPtr<tls_certificate> _certificate;
	bool _running = false;
	atomic<int> _response_timeout{30000}, _max_body_size{10 * 1024 * 1024};

	static bool refuse(HTTPServerResponse& response, HTTPResponse::HTTPStatus status) {
		response.setStatusAndReason(status);
		response.setKeepAlive(false);
		response.setContentLength(0);
		response.send();
		return false;
	}
	bool add_connection(const StreamSocket& socket) {
		lock_guard<mutex> lock(_mutex);
		if (_running) _connections.insert(socket);
		return _running;
	}
	void remove_connection(const StreamSocket& socket) {
		lock_guard<mutex> lock(_mutex);
		_connections.erase(socket);
		_finished.notify_all();
	}
	// Returns false if the request was refused, perhaps before all of it was read.
	bool handle(HTTPServerRequest& request, HTTPServerResponse& response, const StreamSocket& socket) {
		string body;
		size_t limit = _max_body_size;
		if (request.hasContentLength() && request.getContentLength64() > (int64_t)limit) return refuse(response, HTTPResponse::HTTP_REQUEST_ENTITY_TOO_LARGE);
		if (request.getExpectContinue()) response.sendContinue();
		char buffer[8192];
		istream& stream = request.stream();
		while (stream.read(buffer, sizeof(buffer)) || stream.gcount() > 0) {
			body.append(buffer, stream.gcount());
			if (body.size() > limit) return refuse(response, HTTPResponse::HTTP_REQUEST_ENTITY_TOO_LARGE);
		}
		AutoPtr<http_server_request> r;
		try {
			r = new http_server_request(request, response, body, (int)limit);
		} catch (Exception&) {
			return refuse(response, HTTPResponse::HTTP_BAD_REQUEST);
		}
		{
			lock_guard<mutex> lock(_mutex);
			if (!_running) return refuse(response, HTTPResponse::HTTP_SERVICE_UNAVAILABLE);
			_queue.push_back(r);
			_active.insert(r.get());
			_arrived.notify_one();
		}
		auto finish = [&] {
			lock_guard<mutex> lock(_mutex);
			_active.erase(r.get());
			if (r->get_upgraded()) _connections.erase(socket); // It belongs to the script now.
			_finished.notify_all();
			for (auto i = _queue.begin(); i != _queue.end(); i++) { // If the script never asked for it.
				if (i->get() != r.get()) continue;
				_queue.erase(i);
				break;
			}
		};
		try {
			r->wait_for_answer(_response_timeout);
		} catch (...) { // Usually because the client has gone.
			finish();
			throw;
		}
		finish();
		return true;
	}
public:
	~http_server() { stop(); }
	bool start(const SocketAddress& address, int max_connections) {
		if (max_connections < 1 || max_connections > 10000) throw invalid_argument("max_connections must be between 1 and 10000.");
		stop();
		try {
			ServerSocket socket;
			#ifdef _WIN32
				const bool reuse_address = false; // See server_socket_listening_factory.
			#else
				const bool reuse_address = true;
			#endif
			if (address.family() == AddressFamily::IPv6) socket.bind6(address, reuse_address, false);
			else socket.bind(address, reuse_address);
			socket.listen(64);
			HTTPServerParams::Ptr params = new HTTPServerParams;
			params->setMaxThreads(max_connections);
			params->setMaxQueued(max(max_connections, 256)); // Further clients are disconnected.
			params->setTimeout(Timespan(30, 0));
			params->setKeepAliveTimeout(Timespan(5, 0)); // An idle connection occupies a thread.
			_pool.reset(new ThreadPool("http_server", 1, max_connections + 1, 5));
			_server.reset(new TCPServer(new connection_factory(*this, params), *_pool, socket, params));
			_address = socket.address();
			{
				lock_guard<mutex> lock(_mutex);
				_running = true;
			}
			_server->start();
		} catch (Exception& e) { // Such as a port that is in use.
			stop();
			set_last_error(e, address.toString());
			return false;
		}
		return true;
	}
	void stop() {
		{
			lock_guard<mutex> lock(_mutex);
			_running = false;
			for (http_server_request* r : _active) r->drop();
			_queue.clear();
			_arrived.notify_all();
		}
		if (_server) _server->stop(); // Accepts nothing more.
		{
			unique_lock<mutex> lock(_mutex);
			_finished.wait_for(lock, chrono::seconds(1), [this] { return _active.empty(); }); // Time to send the last responses.
			while (!_connections.empty()) { // Repeated for threads that were just about to wait.
				for (StreamSocket socket : _connections) {
					try {
						if (auto* tls = dynamic_cast<tls_socket_impl*>(socket.impl())) tls->abort();
						else socket.shutdown(); // Not close, the thread of the connection still uses it.
					} catch (Exception&) {}
					#ifdef _WIN32
						CancelIoEx((HANDLE)socket.impl()->sockfd(), nullptr); // On Windows, shutdown doesn't wake a thread that is already receiving.
					#endif
				}
				_finished.wait_for(lock, chrono::milliseconds(50), [this] { return _connections.empty(); });
			}
		}
		if (_pool) _pool->joinAll();
		_server.reset();
		_pool.reset();
		_address = SocketAddress();
	}
	bool get_running() const {
		lock_guard<mutex> lock(_mutex);
		return _running;
	}
	SocketAddress get_address() const { return _address; }
	void set_certificate(tls_certificate* certificate) {
		lock_guard<mutex> lock(_mutex);
		_certificate = AutoPtr<tls_certificate>(certificate, true);
	}
	tls_certificate* get_certificate() const {
		lock_guard<mutex> lock(_mutex);
		AutoPtr<tls_certificate> certificate = _certificate;
		return certificate.duplicate();
	}
	http_server_request* get_request(const Timespan& timeout) {
		unique_lock<mutex> lock(_mutex);
		if (_queue.empty() && timeout.totalMicroseconds() > 0) _arrived.wait_for(lock, chrono::microseconds(timeout.totalMicroseconds()), [this] { return !_queue.empty() || !_running; });
		if (_queue.empty()) return nullptr;
		http_server_request* r = _queue.front().duplicate();
		_queue.pop_front();
		return r;
	}
	int get_response_timeout() const { return _response_timeout; }
	void set_response_timeout(int timeout) { _response_timeout = max(timeout, 1); }
	int get_max_body_size() const { return _max_body_size; }
	void set_max_body_size(int size) { _max_body_size = max(size, 0); }
};
static http_server* http_server_factory() { return new http_server; }

void RegisterHTTPServer(asIScriptEngine* engine) {
	engine->RegisterObjectType("http_server_request", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("http_server_request", asBEHAVE_ADDREF, "void f()", asMETHODPR(http_server_request, duplicate, () const, void), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("http_server_request", asBEHAVE_RELEASE, "void f()", asMETHOD(http_server_request, script_release), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "string get_method() const property", asMETHOD(http_server_request, get_method), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "string get_uri() const property", asMETHOD(http_server_request, get_uri), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "string get_path() const property", asMETHOD(http_server_request, get_path), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "string get_body() const property", asMETHOD(http_server_request, get_body), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "socket_address get_client_address() const property", asMETHOD(http_server_request, get_client_address), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "bool get_is_web_socket() const property", asMETHOD(http_server_request, get_is_web_socket), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "bool get_answered() const property", asMETHOD(http_server_request, get_answered), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "string get_header(const string&in name, const string&in default_value = \"\") const", asMETHOD(http_server_request, get_header), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "string get_parameter(const string&in name, const string&in default_value = \"\") const", asMETHOD(http_server_request, get_parameter), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "void set_header(const string&in name, const string&in value)", asMETHOD(http_server_request, set_header), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "bool respond(const string&in body, int status = 200, const string&in content_type = \"text/plain; charset=utf-8\")", asMETHOD(http_server_request, respond), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server_request", "web_socket@ accept_web_socket()", asMETHOD(http_server_request, accept_web_socket), asCALL_THISCALL);
	engine->RegisterObjectType("http_server", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("http_server", asBEHAVE_FACTORY, "http_server@ f()", asFUNCTION(http_server_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour("http_server", asBEHAVE_ADDREF, "void f()", asMETHODPR(http_server, duplicate, () const, void), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("http_server", asBEHAVE_RELEASE, "void f()", asMETHODPR(http_server, release, () const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "bool start(const socket_address&in address, int max_connections = 64)", asMETHOD(http_server, start), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "void stop()", asMETHOD(http_server, stop), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "bool get_running() const property", asMETHOD(http_server, get_running), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "socket_address get_address() const property", asMETHOD(http_server, get_address), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "void set_certificate(tls_certificate@+ certificate) property", asMETHOD(http_server, set_certificate), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "tls_certificate@ get_certificate() const property", asMETHOD(http_server, get_certificate), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "http_server_request@ get_request(const timespan&in timeout = 0)", asMETHOD(http_server, get_request), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "int get_response_timeout() const property", asMETHOD(http_server, get_response_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "void set_response_timeout(int milliseconds) property", asMETHOD(http_server, set_response_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "int get_max_body_size() const property", asMETHOD(http_server, get_max_body_size), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_server", "void set_max_body_size(int bytes) property", asMETHOD(http_server, set_max_body_size), asCALL_THISCALL);
}
