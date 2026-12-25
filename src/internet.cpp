/* internet.cpp - code for wrapping http, ftp and more mostly wrapping PocoNet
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
#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#ifdef __APPLE__
#include <TargetConditionals.h>
#endif
#include <obfuscate.h>
#include <Poco/Buffer.h>
#include <Poco/Format.h>
#include <Poco/NullStream.h>
#include <Poco/RefCountedObject.h>
#include <Poco/Runnable.h>
#include <Poco/StreamCopier.h>
#include <Poco/String.h>
#include <Poco/SynchronizedObject.h>
#include <Poco/Thread.h>
#include <Poco/URI.h>
#include <Poco/URIStreamOpener.h>
#include <Poco/UUIDGenerator.h>
#include <Poco/Net/InvalidCertificateHandler.h>
#include <Poco/Net/Context.h>
#include <Poco/Net/DatagramSocket.h>
#include <Poco/Net/DNS.h>
#include <Poco/Net/FTPClientSession.h>
#include <Poco/Net/HTTPClientSession.h>
#include <Poco/Net/HTTPCredentials.h>
#include <Poco/Net/HTTPMessage.h>
#include <Poco/Net/HTTPResponse.h>
#include <Poco/Net/HTTPRequest.h>
#include <Poco/Net/HTTPSClientSession.h>
#include <Poco/Net/FTPStreamFactory.h>
#include <Poco/Net/HTTPSStreamFactory.h>
#include <Poco/Net/HTTPStreamFactory.h>
#include <Poco/Net/MessageHeader.h>
#include <Poco/Net/ServerSocket.h>
#include <Poco/Net/SSLException.h>
#include <Poco/Net/SSLManager.h>
#include <Poco/Net/SecureStreamSocket.h>
#include <Poco/Net/WebSocket.h>
#include <scriptarray.h>
#include <scriptdictionary.h>
#include <entities.h>
#include "datastreams.h"
#include "internet.h"
#include "last_error.h"
#include "nvgt.h"
#include "nvgt_angelscript.h"
#include "pocostuff.h" // angelscript_refcounted
#include "tls.h"
#include "version.h"

using namespace std;
using namespace Poco;
using namespace Poco::Net;

string html_entities_decode(const string& input) {
	vector<char> buffer(input.size() + 1, '\0');
	decode_html_entities_utf8(buffer.data(), input.c_str());
	return string(buffer.data());
}

string url_encode(const string& url, const string& reserved) {
	string result;
	URI::encode(url, reserved + "+", result); // A plus sign that is left alone means a space to whoever decodes it.
	return result;
}
string url_decode(const string& url, bool plus_as_space) {
	string result, encoded = url;
	if (plus_as_space) {
		// In the path of a URL a plus sign is only a plus sign. Poco takes a value on its own for such a path, so this can't be left to it.
		size_t start = 0;
		if (url.starts_with("/") || url.substr(0, url.find('?')).find("://") != string::npos) start = std::min(url.find('?'), url.size());
		std::replace(encoded.begin() + start, encoded.end(), '+', ' ');
	}
	URI::decode(encoded, result, false);
	return result;
}

template <class T, typename... A> void generic_construct(T* mem, A... args) { new (mem) T(args...); }
template <class T> void generic_copy_construct(T* mem, const T& other) { new (mem) T(other); }
template <class T> void generic_destruct(T* mem) { mem->~T(); }
template <class T> int opCmp(const T& first, const T& second) {
	if (first < second) return -1;
	else if (first > second) return 1;
	else return 0;
}
template <class T> int opCmpNoGT(const T& first, const T& second) {
	// Some classes have operator< and operator==, but not operator>.
	if (first < second) return -1;
	else if (first == second) return 0;
	else return 1;
}

// We will need to wrap any functions that handle std iostreams.
template <class T> bool message_header_write(MessageHeader* h, datastream* ds) {
	if (!ds || !ds->get_ostr()) return false;
	try {
		h->write(*ds->get_ostr());
	} catch (Exception& e) {
		set_last_error(e);
		return false;
	}
	return true;
}
template <class T> bool message_header_read(MessageHeader* h, datastream* ds) {
	if (!ds || !ds->get_istr()) return false;
	try {
		h->read(*ds->get_istr());
	} catch (Exception& e) {
		set_last_error(e);
		return false;
	}
	return true;
}
template<class T> datastream* http_client_send_request(T* s, HTTPRequest& req, f_streamargs) {
	datastream* ds = new datastream(&s->sendRequest(req), p_streamargs);
	ds->no_close = true;
	return ds;
}
template<class T> datastream* http_client_receive_response(T* s, HTTPResponse& response, f_streamargs) {
	datastream* ds = new datastream(&s->receiveResponse(response), p_streamargs);
	ds->no_close = true;
	return ds;
}
template<class T> datastream* ftp_client_begin_download(T* s, const std::string& path, f_streamargs) {
	datastream* ds = new datastream(&s->beginDownload(path), p_streamargs);
	ds->no_close = true;
	return ds;
}
template<class T> datastream* ftp_client_begin_upload(T* s, const std::string& path, f_streamargs) {
	datastream* ds = new datastream(&s->beginUpload(path), p_streamargs);
	ds->no_close = true;
	return ds;
}
template<class T> datastream* ftp_client_begin_list(T* s, const std::string& path, bool extended, f_streamargs) {
	datastream* ds = new datastream(&s->beginList(path, extended), p_streamargs);
	ds->no_close = true;
	return ds;
}

// Some functions for name_value_collection and derivatives that we can't directly wrap.
template <class T> T* name_value_collection_list_factory(uint8_t* buffer) {
	// This is the first time I've written a repeating list factory wrapper for use with Angelscript, so it is heavily based on the example in asAddon/src/scriptdictionary.cpp but omitting the reference type checks.
	T* nvc = new (angelscript_refcounted_create<T>()) T();
	uint32_t length = *(uint32_t*)buffer;
	buffer += 4;
	while (length--) {
		if (uintptr_t(buffer) & 0x3)
			buffer += 4 - (uintptr_t(buffer) & 0x3); // No idea if we need this while only working with strings.
		std::string name = *(std::string*) buffer;
		buffer += sizeof(std::string);
		std::string value = *(std::string*) buffer;
		buffer += sizeof(std::string);
		nvc->add(name, value);
	}
	return nvc;
}
template <class T> const string& name_value_collection_name_at(T* nvc, unsigned int index) {
	if (index >= nvc->size()) throw RangeException(format("index %u into name_value_collection out of bounds (contains %z elements)", index, nvc->size()));
	return (nvc->begin() + index)->first;
}
template <class T> const string& name_value_collection_value_at(T* nvc, unsigned int index) {
	if (index >= nvc->size()) throw RangeException(format("index %u into name_value_collection out of bounds (contains %z elements)", index, nvc->size()));
	return (nvc->begin() + index)->second;
}

// Wrappers for vector->scriptarray conversion.
CScriptArray* host_entry_get_aliases(const HostEntry& e) { return vector_to_scriptarray<string>(e.aliases(), "string"); }
CScriptArray* host_entry_get_addresses(const HostEntry& e) { return vector_to_scriptarray<IPAddress>(e.addresses(), "spec::ip_address"); }

// In NVGT we tend to overuse std::string, make sure sockets can handle this datatype. We should try to register versions of SendBytes and ReceiveBytes that works with a lower level datatype when possible especially because of the unnecessary memory usage incurred with std::string in this case.
template <class T> bool socket_bind(T& sock, const SocketAddress& address, bool reuse_address, bool ipv6_only) {
	sock.bind(address, reuse_address, ipv6_only);
	return true;
}
template <class T> int socket_send_bytes(T& sock, const string& data, int flags) { return sock.sendBytes(data.data(), data.size(), flags); }
template <class T> string socket_receive_bytes(T& sock, int length, int flags) {
	if (!length) return "";
	string result(length, 0); // ooouuuch this initialization to null chars hurts and is a waste, find a way to fix it!
	int recv_len = sock.receiveBytes(result.data(), length, flags);
	result.resize(recv_len > 0 ? recv_len : 0); // Negative if a non-blocking socket has nothing to read.
	return result;
}
// With TLS, data can already be decrypted without the system knowing, and receiving it may take in more than was asked for.
template <class T> bool stream_socket_poll(const T& sock, const Timespan& timeout, int mode) {
	if (!(mode & Socket::SELECT_READ) || !sock.secure()) return sock.poll(timeout, mode);
	Timestamp start;
	Timespan remaining = timeout;
	for (;;) {
		if (sock.available() > 0) return true;
		if (!sock.poll(remaining, mode)) return false;
		if (sock.available() > 0 || sock.poll(Timespan(0), mode)) return true;
		remaining = max<Timespan::TimeDiff>(timeout.totalMicroseconds() - start.elapsed(), 0);
	}
}
template <class T> string socket_receive_bytes_buf(T& sock, int flags, const Timespan& timeout) {
	if constexpr(!std::is_same_v<T, WebSocket>) {
		if (sock.secure()) return stream_socket_poll(sock, timeout, Socket::SELECT_READ) ? socket_receive_bytes(sock, max(sock.available(), 16384), flags) : ""; // Poco would return what it receives without decrypting it.
	}
	Buffer<char> buf(0);
	sock.receiveBytes(buf, flags, timeout);
	return string(buf.begin(), buf.end());
}
template <class T> string socket_receive_available(T& sock) { return socket_receive_bytes_buf<T>(sock, 0, Timespan(100000)); }
bool server_socket_bind(ServerSocket& sock, const SocketAddress& address, bool reuse_address, bool ipv6_only) {
	if (address.family() == AddressFamily::IPv6) sock.bind6(address, reuse_address, ipv6_only);
	else sock.bind(address, reuse_address);
	return true;
}
class script_server_socket : public ServerSocket {
public:
	script_server_socket() : ServerSocket(new tls_server_socket_impl, true) {}
};
ServerSocket* server_socket_factory() { return angelscript_refcounted_factory<ServerSocket, const ServerSocket&>(script_server_socket()); }
ServerSocket* server_socket_listening_factory(const SocketAddress& address, int backlog) {
	script_server_socket sock;
	#ifdef _WIN32
		const bool reuse_address = false; // Windows can always restart a server, there this option would let another program take over the port.
	#else
		const bool reuse_address = true; // Otherwise a server can't be restarted for a minute or more after it had connections.
	#endif
	server_socket_bind(sock, address, reuse_address, false);
	sock.listen(backlog);
	return angelscript_refcounted_factory<ServerSocket, const ServerSocket&>(sock);
}
StreamSocket* server_socket_accept(ServerSocket& sock, const Timespan& timeout) {
	StreamSocket connection;
	if (!static_cast<tls_server_socket_impl*>(sock.impl())->accept(timeout, connection)) return nullptr;
	return angelscript_refcounted_factory<StreamSocket, const StreamSocket&>(connection);
}
void server_socket_set_certificate(ServerSocket& sock, tls_certificate* certificate) { static_cast<tls_server_socket_impl*>(sock.impl())->set_certificate(certificate); }
tls_certificate* server_socket_get_certificate(const ServerSocket& sock) { return static_cast<tls_server_socket_impl*>(sock.impl())->get_certificate(); }
void stream_socket_start_tls(StreamSocket& sock, const string& host_name) {
	if (sock.secure()) throw IllegalStateException("The connection already uses TLS");
	const Timespan timeout = sock.getReceiveTimeout();
	if (timeout == 0) sock.setReceiveTimeout(Timespan(30, 0)); // Otherwise a server that doesn't answer would block the script forever.
	try {
		StreamSocket secure = SecureStreamSocket::attach(sock, host_name, SSLManager::instance().defaultClientContext());
		secure.setReceiveTimeout(timeout);
		sock = secure;
	} catch (Exception&) {
		sock.close(); // So that a script which ignores the error can't go on without encryption.
		throw;
	}
}
DatagramSocket* datagram_socket_bound_factory(const SocketAddress& address, bool reuse_address, bool ipv6_only) {
	DatagramSocket sock(address.family());
	if (address.family() == AddressFamily::IPv6) sock.bind6(address, reuse_address, false, ipv6_only);
	else sock.bind(address, reuse_address);
	return angelscript_refcounted_factory<DatagramSocket, const DatagramSocket&>(sock);
}
bool datagram_socket_bind(DatagramSocket& sock, const SocketAddress& address, bool reuse_address, bool ipv6_only) {
	if (address.family() == AddressFamily::IPv6) sock.bind6(address, reuse_address, false, ipv6_only);
	else sock.bind(address, reuse_address);
	return true;
}
int datagram_socket_send_to(DatagramSocket& sock, const string& data, const SocketAddress& address, int flags) { return sock.sendTo(data.data(), data.size(), address, flags); }
bool datagram_socket_receive_from(DatagramSocket& sock, string& data, SocketAddress& address, const Timespan& timeout) {
	data.clear();
	Timestamp start;
	Timespan remaining = timeout;
	while (sock.poll(remaining, Socket::SELECT_READ)) {
		char buffer[65536]; // No datagram is larger.
		try {
			int size = sock.receiveFrom(buffer, sizeof(buffer), address);
			if (size < 0) return false; // The socket doesn't block, and something else has read the datagram.
			data.assign(buffer, size);
			return true;
		} catch (ConnectionResetException&) {
			// Windows reports here that an earlier datagram reached a computer where nobody listens. This says nothing about the other peers.
		}
		remaining = timeout - Timespan(start.elapsed());
		if (remaining < 0) remaining = 0;
	}
	return false;
}
// A connection for text protocols such as SMTP, FTP, IRC or those of MUDs. Poco::Net::DialogSocket isn't used: its receiveStatusMessage fills the memory if the peer closes the connection in the middle of a reply, a timeout loses the part of a line that has arrived, and it can't be polled from the loop of a game without blocking.
class dialog_socket : public StreamSocket {
	struct input_buffer {
		string data;
		size_t line = 0, searched = 0; // Where the first line begins that receive_status hasn't looked at, and where to continue to search for its end.
		size_t max_size = 65536;
		bool closed = false; // By the peer.
		void consume(size_t size) {
			data.erase(0, size);
			line = searched = 0;
		}
	};
	shared_ptr<input_buffer> _input = make_shared<input_buffer>(); // Shared by all copies, as they are the same connection.
	// Finds the end of the line that begins at _input->line, the next one begins at next.
	bool find_line(size_t& end, size_t& next) {
		input_buffer& in = *_input;
		size_t pos = in.data.find('\n', in.searched);
		if (pos == string::npos) {
			in.searched = in.data.size();
			if (in.searched > in.max_size) throw DataFormatException(format("a received message is longer than %z bytes", in.max_size));
			if (!in.closed || in.line >= in.data.size()) return false;
			end = next = in.data.size();
		} else {
			end = pos;
			next = pos + 1;
		}
		if (end > in.line && in.data[end - 1] == '\r') end--;
		if (end > in.max_size) throw DataFormatException(format("a received message is longer than %z bytes", in.max_size));
		return true;
	}
	// Waits for more data. Returns false if none has arrived in time or if the peer has closed the connection.
	bool fill(const Timespan& timeout, const Timestamp& start) {
		if (_input->closed) return false;
		const Timespan remaining = max<Timespan::TimeDiff>(timeout.totalMicroseconds() - start.elapsed(), 0);
		if (!stream_socket_poll<StreamSocket>(*this, remaining, SELECT_READ)) return false;
		char buffer[16384];
		int size = StreamSocket::receiveBytes(buffer, sizeof(buffer));
		if (size > 0) _input->data.append(buffer, size);
		else if (size == 0) _input->closed = true;
		return size >= 0 || start.elapsed() < timeout.totalMicroseconds(); // Negative if a non-blocking socket has nothing to read after all.
	}
public:
	dialog_socket() {}
	dialog_socket(const SocketAddress& address) : StreamSocket(address) {}
	dialog_socket(SocketAddress::Family family) : StreamSocket(family) {}
	dialog_socket(const Socket& sock) : StreamSocket(sock) {}
	dialog_socket(const dialog_socket& sock) = default;
	dialog_socket& operator=(const Socket& sock) {
		StreamSocket::operator=(sock);
		const size_t max_size = _input->max_size;
		_input = make_shared<input_buffer>();
		_input->max_size = max_size;
		return *this;
	}
	dialog_socket& operator=(const dialog_socket& sock) = default;
	// The functions of StreamSocket below must take what has been read ahead into account.
	void connect(const SocketAddress& address) {
		StreamSocket::connect(address);
		reset_input();
	}
	void connect(const SocketAddress& address, const Timespan& timeout) {
		StreamSocket::connect(address, timeout);
		reset_input();
	}
	void connectNB(const SocketAddress& address) {
		StreamSocket::connectNB(address);
		reset_input();
	}
	void close() {
		StreamSocket::close();
		reset_input();
	}
	bool poll(const Timespan& timeout, int mode) const { return (mode & SELECT_READ) && !_input->data.empty() || StreamSocket::poll(timeout, mode); }
	int available() const { return int(_input->data.size()) + StreamSocket::available(); }
	int receiveBytes(void* buffer, int length, int flags = 0) {
		if (_input->data.empty()) return StreamSocket::receiveBytes(buffer, length, flags);
		length = int(min(size_t(max(length, 0)), _input->data.size()));
		memcpy(buffer, _input->data.data(), length);
		if (!(flags & MSG_PEEK)) _input->consume(length);
		return length;
	}
	int receiveBytes(Buffer<char>& buffer, int flags, const Timespan& timeout) {
		if (_input->data.empty()) return StreamSocket::receiveBytes(buffer, flags, timeout);
		buffer.resize(_input->data.size(), false);
		return receiveBytes(buffer.begin(), int(buffer.size()), flags);
	}
	void reset_input() {
		_input->consume(_input->data.size());
		_input->closed = false;
	}
	void start_tls(const string& host_name) {
		stream_socket_start_tls(*this, host_name);
		reset_input(); // Whatever came before the handshake isn't protected by it, so an attacker could have put it there to be taken for an encrypted answer.
	}
	void send_message(const string& message) {
		if (message.find_first_of("\r\n") != string::npos) throw InvalidArgumentException("a message can't contain line breaks"); // Text from a player could otherwise add commands of its own.
		const string line = message + "\r\n";
		for (size_t sent = 0; sent < line.size();) {
			int size = sendBytes(line.data() + sent, int(line.size() - sent));
			if (size > 0) sent += size;
			else if (!StreamSocket::poll(Timespan(30, 0), SELECT_WRITE)) throw TimeoutException("the message could not be sent"); // Only a non-blocking socket gets here.
		}
	}
	bool receive_message(string& message, const Timespan& timeout) {
		message.clear();
		const Timestamp start;
		_input->line = _input->searched = 0;
		size_t end, next;
		while (!find_line(end, next)) {
			if (!fill(timeout, start) && !_input->closed) return false;
			if (_input->closed && _input->data.empty()) return false;
		}
		message.assign(_input->data, 0, end);
		_input->consume(next);
		return true;
	}
	// Receives a reply of one or more lines as defined by RFC 959 and RFC 5321: all but the last line of a longer one begin with the code and a hyphen, though FTP servers may leave this out between the first line and the last one.
	int receive_status(string& message, const Timespan& timeout) {
		message.clear();
		const Timestamp start;
		auto get_status = [this](size_t line, size_t end, char& separator) {
			const string& data = _input->data;
			if (end - line < 3 || !all_of(data.begin() + line, data.begin() + line + 3, [](char c) { return c >= '0' && c <= '9'; })) return 0;
			separator = end - line == 3 ? ' ' : data[line + 3];
			return separator == ' ' || separator == '-' ? (data[line] - '0') * 100 + (data[line + 1] - '0') * 10 + data[line + 2] - '0' : 0;
		};
		auto take = [this, &message](size_t size) {
			for (size_t i = 0; i < size; i++) {
				if (_input->data[i] != '\r' || i + 1 < size && _input->data[i + 1] != '\n') message += _input->data[i];
			}
			if (message.ends_with('\n')) message.pop_back();
			_input->consume(size);
		};
		for (;;) {
			size_t end, next;
			while (!find_line(end, next)) {
				if (_input->closed) {
					if (_input->data.empty()) return -1;
					take(_input->data.size());
					set_last_error(LAST_ERROR_CONNECTION_LOST, "The connection was closed in the middle of a reply");
					return -1;
				}
				if (!fill(timeout, start) && !_input->closed) return -1;
			}
			char first = ' ', separator = ' ';
			const int status = get_status(0, _input->line ? 4 : end, first); // Only a first line with a hyphen after the code can have been passed.
			if (!status || first == ' ' || _input->line > 0 && get_status(_input->line, end, separator) == status && separator == ' ') {
				take(next);
				return status;
			}
			_input->line = _input->searched = next;
		}
	}
	bool get_eof() const { return _input->closed && _input->data.empty(); }
	void set_max_message_size(unsigned int size) {
		if (!size) throw InvalidArgumentException("the maximum size of a message can't be 0");
		_input->max_size = size;
	}
	unsigned int get_max_message_size() const { return _input->max_size; }
};
int websocket_send_frame(WebSocket& sock, const string& data, int flags) { return sock.sendFrame(data.data(), data.size(), flags); }
string websocket_receive_frame(WebSocket& sock, int& flags) {
	Buffer<char> buf(0);
	int recv_len = sock.receiveFrame(buf, flags);
	if (recv_len == 0) return "";
	return string(buf.begin(), buf.end());
}


template <class T> void RegisterNameValueCollection(asIScriptEngine* engine, const string& type) {
	angelscript_refcounted_register<T>(engine, type.c_str());
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f()", type).c_str(), asFUNCTION(angelscript_refcounted_factory<T>), asCALL_CDECL);
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const %s&in other)", type, type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const T&>)), asCALL_CDECL);
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_LIST_FACTORY, format("%s@ f(int&in) {repeat {string, string}}", type).c_str(), asFUNCTION(name_value_collection_list_factory<T>), asCALL_CDECL);
	engine->RegisterObjectMethod(type.c_str(), format("%s& opAssign(const %s&in other)", type, type).c_str(), asMETHODPR(T, operator=, (const T&), T&), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "const string& get_opIndex(const string&in name) const property", asMETHOD(T, operator[]), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_opIndex(const string&in name, const string&in value) property", asMETHOD(T, set), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set(const string&in name, const string&in value)", asMETHOD(T, set), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void add(const string&in name, const string&in value)", asMETHOD(T, add), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "string get(const string&in name, const string&in default_value = \"\") const", asMETHODPR(T, get, (const string&, const string&) const, string), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool exists(const string&in name) const", asMETHOD(T, has), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool empty() const", asMETHOD(T, empty), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "uint64 size() const", asMETHOD(T, size), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void erase(const string&in name)", asMETHODPR(T, erase, (const std::string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void secure_erase(const string&in name)", asMETHODPR(T, secureErase, (const std::string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void clear()", asMETHOD(T, clear), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "const string& name_at(uint index) const", asFUNCTION(name_value_collection_name_at<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "const string& value_at(uint index) const", asFUNCTION(name_value_collection_value_at<T>), asCALL_CDECL_OBJFIRST);
}
template <class T, class P> void RegisterMessageHeader(asIScriptEngine* engine, const string& type, const string& parent) {
	RegisterNameValueCollection<T>(engine, type);
	engine->RegisterObjectMethod(parent.c_str(), format("%s@ opCast()", type).c_str(), asFUNCTION((angelscript_refcounted_refcast<P, T>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), format("%s@ opImplCast()", parent).c_str(), asFUNCTION((angelscript_refcounted_refcast<T, P>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "bool write(datastream@+ stream) const", asFUNCTION(message_header_write<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "bool read(datastream@+ stream)", asFUNCTION(message_header_read<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "bool get_auto_decode() const property", asMETHOD(T, getAutoDecode), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_auto_decode(bool enabled) property", asMETHOD(T, setAutoDecode), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "string get_decoded(const string&in name, const string&in default_value = \"\")", asMETHODPR(T, getDecoded, (const std::string&, const std::string&) const, std::string), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int get_field_limit() const property", asMETHOD(T, getFieldLimit), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_field_limit(int limit) property", asMETHOD(T, setFieldLimit), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int get_name_length_limit() const property", asMETHOD(T, getNameLengthLimit), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_name_length_limit(int limit) property", asMETHOD(T, setNameLengthLimit), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int get_value_length_limit() const property", asMETHOD(T, getValueLengthLimit), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_value_length_limit(int limit) property", asMETHOD(T, setValueLengthLimit), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool has_token(const string&in name, const string&in token)", asMETHOD(T, hasToken), asCALL_THISCALL);
}
template <class T, class P> void RegisterHTTPMessage(asIScriptEngine* engine, const string& type, const string& parent) {
	RegisterMessageHeader<T, P>(engine, type, parent);
	engine->RegisterObjectMethod(type.c_str(), "void set_version(const string&in version) property", asMETHOD(T, setVersion), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "const string& get_version() const property", asMETHOD(T, getVersion), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_content_length(int64 length) property", asMETHOD(T, setContentLength64), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int64 get_content_length() const property", asMETHOD(T, getContentLength64), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_has_content_length() const property", asMETHOD(T, hasContentLength), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_transfer_encoding(const string&in encoding) property", asMETHOD(T, setTransferEncoding), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "string get_transfer_encoding() const property", asMETHOD(T, getTransferEncoding), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_chunked_transfer_encoding(bool enabled) property", asMETHOD(T, setChunkedTransferEncoding), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_chunked_transfer_encoding() const property", asMETHOD(T, getChunkedTransferEncoding), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_content_type(const string&in media_type) property", asMETHODPR(T, setContentType, (const string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "string get_content_type() const property", asMETHOD(T, getContentType), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_keep_alive(bool enabled) property", asMETHOD(T, setKeepAlive), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_keep_alive() const property", asMETHOD(T, getKeepAlive), asCALL_THISCALL);
}
template <class T, class P> void RegisterHTTPRequest(asIScriptEngine* engine, const string& type, const string& parent) {
	RegisterHTTPMessage<T, P>(engine, type, parent);
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const string&in method, const string&in uri, const string&in version = HTTP_1_1)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const string&, const string&, const string&>)), asCALL_CDECL);
	engine->RegisterObjectMethod(type.c_str(), "void set_method(const string&in method) property", asMETHOD(T, setMethod), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "const string& get_method() const property", asMETHOD(T, getMethod), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_uri(const string&in uri) property", asMETHOD(T, setURI), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "const string& get_uri() const property", asMETHOD(T, getURI), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_host(const string&in host) property", asMETHODPR(T, setHost, (const string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_host(const string&in host, uint16 port) property", asMETHODPR(T, setHost, (const string&, uint16_t), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "const string& get_host() const property", asMETHOD(T, getHost), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_cookies(const name_value_collection& cookies)", asMETHOD(T, setCookies), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void get_cookies(name_value_collection& cookies) const", asMETHOD(T, getCookies), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_has_credentials() const property", asMETHOD(T, hasCredentials), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void get_credentials(string& scheme, string& auth_info) const", asMETHODPR(T, getCredentials, (string&, string&) const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_credentials(const string&in scheme, const string&in auth_info)", asMETHODPR(T, setCredentials, (const string&, const string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void remove_credentials()", asMETHOD(T, removeCredentials), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_expect_continue() const property", asMETHOD(T, getExpectContinue), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_expect_continue(bool expect) property", asMETHOD(T, setExpectContinue), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_has_proxy_credentials() const property", asMETHOD(T, hasProxyCredentials), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void get_proxy_credentials(string& scheme, string& auth_info) const", asMETHOD(T, getProxyCredentials), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_proxy_credentials(const string&in scheme, const string&in auth_info)", asMETHOD(T, setProxyCredentials), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void remove_proxy_credentials()", asMETHOD(T, removeProxyCredentials), asCALL_THISCALL);
}
template <class T, class P> void RegisterHTTPResponse(asIScriptEngine* engine, const string& type, const string& parent) {
	RegisterHTTPMessage<T, P>(engine, type, parent);
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(http_status status)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, HTTPResponse::HTTPStatus>)), asCALL_CDECL);
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(http_status status, const string&in reason)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, HTTPResponse::HTTPStatus, const string&>)), asCALL_CDECL);
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const string&in version, http_status status, const string&in reason)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const string&, HTTPResponse::HTTPStatus, const string&>)), asCALL_CDECL);
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const string&in version, http_status status)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const string&, HTTPResponse::HTTPStatus>)), asCALL_CDECL);
	engine->RegisterObjectMethod(type.c_str(), "void set_status(http_status status) property", asMETHODPR(T, setStatus, (HTTPResponse::HTTPStatus), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "http_status get_status() const property", asMETHOD(T, getStatus), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_status(const string&in status)", asMETHODPR(T, setStatus, (const string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_reason(const string&in reason) property", asMETHOD(T, setReason), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "const string& get_reason() const property", asMETHOD(T, getReason), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_status_and_reason(http_status status, const string&in reason)", asMETHODPR(T, setStatusAndReason, (HTTPResponse::HTTPStatus, const string&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_status_and_reason(http_status status)", asMETHODPR(T, setStatusAndReason, (HTTPResponse::HTTPStatus), void), asCALL_THISCALL);
}
template <class T> void RegisterHTTPSession(asIScriptEngine* engine, const string& type) {
	angelscript_refcounted_register<T>(engine, type.c_str());
	engine->RegisterObjectMethod(type.c_str(), "void set_keep_alive(bool enabled) property", asMETHOD(T, setKeepAlive), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_keep_alive() const property", asMETHOD(T, getKeepAlive), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_connected() const property", asMETHOD(T, connected), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void abort()", asMETHOD(T, abort), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_keep_alive_timeout(const timespan&in timeout) property", asMETHOD(T, setKeepAliveTimeout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "timespan get_keep_alive_timeout() const property", asMETHOD(T, getKeepAliveTimeout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_send_timeout(const timespan&in timeout) property", asMETHOD(T, setSendTimeout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "timespan get_send_timeout() const property", asMETHOD(T, getSendTimeout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_receive_timeout(const timespan&in timeout) property", asMETHOD(T, setReceiveTimeout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "timespan get_receive_timeout() const property", asMETHOD(T, getReceiveTimeout), asCALL_THISCALL);
}
template <class T> void RegisterHTTPClientSession(asIScriptEngine* engine, const string& type) {
	RegisterHTTPSession<T>(engine, type);
	if constexpr(std::is_same<T, HTTPSClientSession>::value) engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const string&in host, uint16 port = 443)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const string&, uint16_t>)), asCALL_CDECL);
	else engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const string&in host, uint16 port = 80)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const string&, uint16_t>)), asCALL_CDECL);
	engine->RegisterObjectMethod(type.c_str(), "void set_host(const string&in host) property", asMETHOD(T, setHost), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "const string& get_host() const property", asMETHOD(T, getHost), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_port(uint16 port) property", asMETHOD(T, setPort), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "uint16 get_port() const property", asMETHOD(T, getPort), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "datastream@ send_request(http_request& request, const string&in encoding = \"\", int byteorder = STREAM_BYTE_ORDER_NATIVE)", asFUNCTION(http_client_send_request<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "datastream@ receive_response(http_response& response, const string&in encoding = \"\", int byteorder = STREAM_BYTE_ORDER_NATIVE)", asFUNCTION(http_client_receive_response<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "bool peek_response(http_response& response)", asMETHOD(T, peekResponse), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void flush_request()", asMETHOD(T, flushRequest), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void reset()", asMETHOD(T, reset), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_secure() const property", asMETHOD(T, secure), asCALL_THISCALL);
}
template <class T> void RegisterFTPClientSession(asIScriptEngine* engine, const std::string& type) {
	angelscript_refcounted_register<T>(engine, type.c_str());
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(uint16 active_data_port = 0)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, uint16_t>)), asCALL_CDECL);
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const string&in host, uint16 port = 21, const string&in username = \"\", const string&in password = \"\", uint16 active_data_port = 0)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const string&, uint16_t, const string&, const string&, uint16_t>)), asCALL_CDECL);
	engine->RegisterObjectMethod(type.c_str(), "void set_passive(bool passive, bool use_rfc1738 = true)", asMETHOD(T, setPassive), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_passive() const property", asMETHOD(T, getPassive), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void open(const string&in host, uint16 port, const string&in username = \"\", const string&in password = \"\")", asMETHOD(T, open), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void login(const string&in username, const string&in password)", asMETHOD(T, login), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void logout()", asMETHOD(T, logout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void close()", asMETHOD(T, close), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "string system_type()", asMETHOD(T, systemType), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_file_type(ftp_file_type type) property", asMETHOD(T, setFileType), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "ftp_file_type get_file_type() const property", asMETHOD(T, getFileType), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_working_directory(const string&in path)", asMETHOD(T, setWorkingDirectory), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "string get_working_directory()", asMETHOD(T, getWorkingDirectory), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void cdup()", asMETHOD(T, cdup), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void rename(const string&in source, const string&in destination)", asMETHOD(T, rename), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void remove(const string&in path)", asMETHOD(T, remove), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void create_directory(const string&in path)", asMETHOD(T, createDirectory), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void remove_directory(const string&in path)", asMETHOD(T, removeDirectory), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "datastream@ begin_download(const string&in path, const string&in encoding = \"\", int byteorder = STREAM_BYTE_ORDER_NATIVE)", asFUNCTION(ftp_client_begin_download<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "void end_download()", asMETHOD(T, endDownload), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "datastream@ begin_upload(const string&in path, const string&in encoding = \"\", int byteorder = STREAM_BYTE_ORDER_NATIVE)", asFUNCTION(ftp_client_begin_upload<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "void end_upload()", asMETHOD(T, endUpload), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "datastream@ begin_list(const string&in path = \"\", bool extended = false, const string&in encoding = \"\", int byteorder = STREAM_BYTE_ORDER_NATIVE)", asFUNCTION(ftp_client_begin_list<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "void end_list()", asMETHOD(T, endList), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void abort()", asMETHOD(T, abort), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int send_command(const string&in command, string& response)", asMETHODPR(T, sendCommand, (const string&, string&), int), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int send_command(const string&in command, const string&in argument, string& response)", asMETHODPR(T, sendCommand, (const string&, const string&, string&), int), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_is_open() const property", asMETHOD(T, isOpen), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_is_logged_in() const property", asMETHOD(T, isLoggedIn), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_is_secure() const property", asMETHOD(T, isSecure), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "const string& get_welcome_message() const property", asMETHOD(T, welcomeMessage), asCALL_THISCALL);
}
void RegisterHTTPCredentials(asIScriptEngine* engine) {
	angelscript_refcounted_register<HTTPCredentials>(engine, "http_credentials");
	engine->RegisterObjectBehaviour("http_credentials", asBEHAVE_FACTORY, "http_credentials@ f()", asFUNCTION((angelscript_refcounted_factory<HTTPCredentials>)), asCALL_CDECL);
	engine->RegisterObjectBehaviour("http_credentials", asBEHAVE_FACTORY, "http_credentials@ f(const string&in username, const string&in password)", asFUNCTION((angelscript_refcounted_factory<HTTPCredentials, const string&, const string&>)), asCALL_CDECL);
	engine->RegisterObjectMethod("http_credentials", "void from_user_info(const string&in user_info)", asMETHOD(HTTPCredentials, fromUserInfo), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "void from_uri(const spec::uri&in uri)", asMETHOD(HTTPCredentials, fromURI), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "void clear()", asMETHOD(HTTPCredentials, clear), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "void set_username(const string&in username) property", asMETHOD(HTTPCredentials, setUsername), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "const string& get_username() const property", asMETHOD(HTTPCredentials, getUsername), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "void set_password(const string&in password) property", asMETHOD(HTTPCredentials, setPassword), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "const string& get_password() const property", asMETHOD(HTTPCredentials, getPassword), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "void set_host(const string&in host) property", asMETHOD(HTTPCredentials, setHost), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "const string& get_host() const property", asMETHOD(HTTPCredentials, getHost), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "bool get_empty() const property", asMETHOD(HTTPCredentials, empty), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "void authenticate(http_request& request, const http_response&in response)", asMETHOD(HTTPCredentials, authenticate), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "void update_auth_info(http_request& request)", asMETHOD(HTTPCredentials, updateAuthInfo), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "void proxy_authenticate(http_request& request, const http_response&in response)", asMETHOD(HTTPCredentials, proxyAuthenticate), asCALL_THISCALL);
	engine->RegisterObjectMethod("http_credentials", "void update_proxy_auth_info(http_request& request)", asMETHOD(HTTPCredentials, updateProxyAuthInfo), asCALL_THISCALL);
	engine->RegisterGlobalFunction("bool http_credentials_is_basic(const string&in header)", asFUNCTION(HTTPCredentials::isBasicCredentials), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool http_credentials_is_digest(const string&in header)", asFUNCTION(HTTPCredentials::isDigestCredentials), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool http_credentials_is_ntlm(const string&in header)", asFUNCTION(HTTPCredentials::isNTLMCredentials), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool http_credentials_is_basic(const http_request&in request)", asFUNCTION(HTTPCredentials::hasBasicCredentials), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool http_credentials_is_digest(const http_request&in request)", asFUNCTION(HTTPCredentials::hasDigestCredentials), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool http_credentials_is_ntlm(const http_request&in request)", asFUNCTION(HTTPCredentials::hasNTLMCredentials), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool http_credentials_is_proxy_basic(const http_request&in request)", asFUNCTION(HTTPCredentials::hasProxyBasicCredentials), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool http_credentials_is_proxy_digest(const http_request&in request)", asFUNCTION(HTTPCredentials::hasProxyDigestCredentials), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool http_credentials_is_proxy_ntlm(const http_request&in request)", asFUNCTION(HTTPCredentials::hasProxyNTLMCredentials), asCALL_CDECL);
	engine->RegisterGlobalFunction("void http_credentials_extract(const string&in user_info, string&out username, string&out password)", asFUNCTIONPR(HTTPCredentials::extractCredentials, (const string&, string&, string&), void), asCALL_CDECL);
	engine->RegisterGlobalFunction("void http_credentials_extract(const spec::uri&in uri, string&out username, string&out password)", asFUNCTIONPR(HTTPCredentials::extractCredentials, (const URI&, string&, string&), void), asCALL_CDECL);
}
void RegisterIPAddress(asIScriptEngine* engine) {
	// Also registers SocketAddress as an aside.
	engine->SetDefaultNamespace("spec");
	engine->RegisterEnum("ip_address_family");
	engine->RegisterEnumValue("ip_address_family", "IP_FAMILY_UNKNOWN", AddressFamily::UNKNOWN);
	#ifdef POCO_HAS_UNIX_SOCKET
	engine->RegisterEnumValue("ip_address_family", "IP_FAMILY_unix_local", AddressFamily::UNIX_LOCAL);
	#else
	engine->RegisterEnumValue("ip_address_family", "IP_FAMILY_unix_local", AddressFamily::UNKNOWN);
	#endif
	engine->RegisterEnumValue("ip_address_family", "IP_FAMILY_IPV4", AddressFamily::IPv4);
	engine->RegisterEnumValue("ip_address_family", "IP_FAMILY_IPV6", AddressFamily::IPv6);
	engine->RegisterObjectType("ip_address", sizeof(IPAddress), asOBJ_VALUE | asGetTypeTraits<IPAddress>());
	engine->RegisterObjectBehaviour("ip_address", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(generic_construct<IPAddress>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("ip_address", asBEHAVE_CONSTRUCT, "void f(ip_address_family family)", asFUNCTION((generic_construct<IPAddress, AddressFamily::Family>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("ip_address", asBEHAVE_CONSTRUCT, "void f(const string&in addr)", asFUNCTION((generic_construct<IPAddress, const string&>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("ip_address", asBEHAVE_CONSTRUCT, "void f(const string&in addr, ip_address_family family)", asFUNCTION((generic_construct<IPAddress, const string&, AddressFamily::Family>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("ip_address", asBEHAVE_CONSTRUCT, "void f(const ip_address&in other)", asFUNCTION(generic_copy_construct<IPAddress>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("ip_address", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(generic_destruct<IPAddress>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("ip_address", "ip_address& opAssign(const ip_address&in addr)", asMETHODPR(IPAddress, operator=, (const IPAddress&), IPAddress&), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_v4() const property", asMETHOD(IPAddress, isV4), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_v6() const property", asMETHOD(IPAddress, isV6), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "ip_address_family get_family() const property", asMETHOD(IPAddress, family), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "uint get_scope() const property", asMETHOD(IPAddress, scope), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "string opImplConv() const", asMETHOD(IPAddress, toString), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_wildcard() const property", asMETHOD(IPAddress, isWildcard), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_broadcast() const property", asMETHOD(IPAddress, isBroadcast), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_loopback() const property", asMETHOD(IPAddress, isLoopback), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_multicast() const property", asMETHOD(IPAddress, isMulticast), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_unicast() const property", asMETHOD(IPAddress, isUnicast), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_link_local() const property", asMETHOD(IPAddress, isLinkLocal), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_site_local() const property", asMETHOD(IPAddress, isSiteLocal), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_IPV4_compatible() const property", asMETHOD(IPAddress, isIPv4Compatible), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_IPV4_mapped() const property", asMETHOD(IPAddress, isIPv4Mapped), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_well_known_multicast() const property", asMETHOD(IPAddress, isWellKnownMC), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_node_local_multicast() const property", asMETHOD(IPAddress, isNodeLocalMC), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_link_local_multicast() const property", asMETHOD(IPAddress, isLinkLocalMC), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_site_local_multicast() const property", asMETHOD(IPAddress, isSiteLocalMC), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_org_local_multicast() const property", asMETHOD(IPAddress, isOrgLocalMC), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool get_is_global_multicast() const property", asMETHOD(IPAddress, isGlobalMC), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "bool opEquals(const ip_address&in addr) const", asMETHOD(IPAddress, operator==), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "int opCmp(const ip_address&in other)", asFUNCTION(opCmp<IPAddress>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("ip_address", "ip_address opAnd(const ip_address&in addr) const", asMETHOD(IPAddress, operator&), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "ip_address opOr(const ip_address&in addr) const", asMETHOD(IPAddress, operator|), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "ip_address opXor(const ip_address&in addr) const", asMETHOD(IPAddress, operator^), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "ip_address opCom() const", asMETHOD(IPAddress, operator~), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "uint get_prefix_length() const property", asMETHOD(IPAddress, prefixLength), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "void mask(const ip_address&in mask)", asMETHODPR(IPAddress, mask, (const IPAddress&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod("ip_address", "void mask(const ip_address&in mask, const ip_address&in set)", asMETHODPR(IPAddress, mask, (const IPAddress&, const IPAddress&), void), asCALL_THISCALL);
	engine->RegisterGlobalFunction("bool parse_ip_address(const string&in addr_in, ip_address&out addr_out)", asFUNCTION(IPAddress::tryParse), asCALL_CDECL);
	engine->RegisterGlobalFunction("ip_address wildcard_ip_address(spec::ip_address_family family)", asFUNCTION(IPAddress::wildcard), asCALL_CDECL);
	engine->RegisterGlobalFunction("ip_address broadcast_ip_address()", asFUNCTION(IPAddress::broadcast), asCALL_CDECL);
	engine->SetDefaultNamespace("");
	engine->RegisterObjectType("socket_address", sizeof(SocketAddress), asOBJ_VALUE | asGetTypeTraits<SocketAddress>());
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(generic_construct<SocketAddress>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(spec::ip_address_family family) explicit", asFUNCTION((generic_construct<SocketAddress, AddressFamily::Family>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(uint16 port) explicit", asFUNCTION((generic_construct<SocketAddress, uint16_t>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(const spec::ip_address&in addr, uint16 port)", asFUNCTION((generic_construct<SocketAddress, const IPAddress&, uint16_t>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(const string&in host_and_port)", asFUNCTION((generic_construct<SocketAddress, const string&>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(const string&in host, uint16 port)", asFUNCTION((generic_construct<SocketAddress, const string&, uint16_t>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(spec::ip_address_family family, uint16 port)", asFUNCTION((generic_construct<SocketAddress, AddressFamily::Family, uint16_t>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(spec::ip_address_family family, const string&in addr)", asFUNCTION((generic_construct<SocketAddress, AddressFamily::Family, const string&>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(spec::ip_address_family family, const string&in host, uint16 port)", asFUNCTION((generic_construct<SocketAddress, AddressFamily::Family, const string&, uint16_t>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(spec::ip_address_family family, const string&in host, const string&in port)", asFUNCTION((generic_construct<SocketAddress, AddressFamily::Family, const string&, const string&>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_CONSTRUCT, "void f(const socket_address&in other)", asFUNCTION(generic_copy_construct<SocketAddress>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("socket_address", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(generic_destruct<SocketAddress>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("socket_address", "socket_address& opAssign(const socket_address&in addr)", asMETHODPR(SocketAddress, operator=, (const SocketAddress&), SocketAddress&), asCALL_THISCALL);
	engine->RegisterObjectMethod("socket_address", "spec::ip_address get_host() const property", asMETHOD(SocketAddress, host), asCALL_THISCALL);
	engine->RegisterObjectMethod("socket_address", "uint16 get_port() const property", asMETHOD(SocketAddress, port), asCALL_THISCALL);
	engine->RegisterObjectMethod("socket_address", "string opImplConv() const", asMETHOD(SocketAddress, toString), asCALL_THISCALL);
	engine->RegisterObjectMethod("socket_address", "spec::ip_address_family get_family() const property", asMETHOD(SocketAddress, family), asCALL_THISCALL);
	engine->RegisterObjectMethod("socket_address", "int opCmp(const socket_address&in other)", asFUNCTION(opCmpNoGT<SocketAddress>), asCALL_CDECL_OBJFIRST);
}
template <class T> void RegisterSocket(asIScriptEngine* engine, const std::string& type) {
	angelscript_refcounted_register<T>(engine, type.c_str());
	if constexpr(!std::is_same_v<T, WebSocket> && !std::is_same_v<T, ServerSocket>) engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f()", type).c_str(), asFUNCTION(angelscript_refcounted_factory<T>), asCALL_CDECL);
	if (type != "socket") 	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const socket&in sock)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const Socket&>)), asCALL_CDECL);
	engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const %s&in sock)", type, type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const T&>)), asCALL_CDECL);
	if (type != "socket") 	engine->RegisterObjectMethod(type.c_str(), format("%s& opAssign(const socket&in sock)", type).c_str(), asMETHODPR(T, operator=, (const Socket&), T&), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), format("%s& opAssign(const %s&in socket)", type, type).c_str(), asMETHODPR(T, operator=, (const T&), T&), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), format("int opCmp(const %s&in other)", type).c_str(), asFUNCTION(opCmp<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), format("socket_type get_type() const property", type).c_str(), asMETHOD(T, type), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_is_null() const property", asMETHOD(T, isNull), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_is_stream() const property", asMETHOD(T, isStream), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_is_datagram() const property", asMETHOD(T, isDatagram), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_is_raw() const property", asMETHOD(T, isRaw), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void close()", asMETHOD(T, close), asCALL_THISCALL);
	if constexpr(std::is_base_of_v<StreamSocket, T>) engine->RegisterObjectMethod(type.c_str(), "bool poll(const timespan&in timeout, int mode) const", asFUNCTION(stream_socket_poll<T>), asCALL_CDECL_OBJFIRST);
	else engine->RegisterObjectMethod(type.c_str(), "bool poll(const timespan&in timeout, int mode) const", asMETHOD(T, poll), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int get_available() const property", asMETHOD(T, available), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int get_error() const property", asMETHOD(T, getError), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_send_buffer_size(int size) property", asMETHOD(T, setSendBufferSize), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int get_send_buffer_size() const property", asMETHOD(T, getSendBufferSize), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_receive_buffer_size(int size) property", asMETHOD(T, setReceiveBufferSize), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int get_receive_buffer_size() const property", asMETHOD(T, getReceiveBufferSize), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_send_timeout(const timespan&in timeout) property", asMETHOD(T, setSendTimeout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "timespan get_send_timeout() const property", asMETHOD(T, getSendTimeout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_receive_timeout(const timespan&in timeout) property", asMETHOD(T, setReceiveTimeout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "timespan get_receive_timeout() const property", asMETHOD(T, getReceiveTimeout), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_option(int level, int option, int value)", asMETHODPR(T, setOption, (int, int, int), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_option(int level, int option, uint value)", asMETHODPR(T, setOption, (int, int, unsigned), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_option(int level, int option, uint8 value)", asMETHODPR(T, setOption, (int, int, unsigned char), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_option(int level, int option, const timespan&in value)", asMETHODPR(T, setOption, (int, int, const Timespan&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_option(int level, int option, const spec::ip_address&in value)", asMETHODPR(T, setOption, (int, int, const IPAddress&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void get_option(int level, int option, int&out value) const", asMETHODPR(T, getOption, (int, int, int&) const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void get_option(int level, int option, uint&out value) const", asMETHODPR(T, getOption, (int, int, unsigned&) const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void get_option(int level, int option, uint8&out value) const", asMETHODPR(T, getOption, (int, int, unsigned char&) const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void get_option(int level, int option, timespan&out value) const", asMETHODPR(T, getOption, (int, int, Timespan&) const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void get_option(int level, int option, spec::ip_address&out value)", asMETHODPR(T, getOption, (int, int, IPAddress&) const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_linger(bool on, int seconds)", asMETHOD(T, setLinger), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void get_linger(bool&out on, int&out seconds)", asMETHOD(T, getLinger), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_no_delay(bool flag) property", asMETHOD(T, setNoDelay), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_no_delay() const property", asMETHOD(T, getNoDelay), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_keep_alive(bool flag) property", asMETHOD(T, setKeepAlive), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_keep_alive() const property", asMETHOD(T, getKeepAlive), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_reuse_address(bool flag) property", asMETHOD(T, setReuseAddress), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_reuse_address() const property", asMETHOD(T, getReuseAddress), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_reuse_port(bool flag) property", asMETHOD(T, setReusePort), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_reuse_port() const property", asMETHOD(T, getReusePort), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_oob_inline(bool flag) property", asMETHOD(T, setOOBInline), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_oob_inline() const property", asMETHOD(T, getOOBInline), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void set_blocking(bool flag) property", asMETHOD(T, setBlocking), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_blocking() const property", asMETHOD(T, getBlocking), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "socket_address get_address() const property", asMETHOD(T, address), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "socket_address get_peer_address() const property", asMETHOD(T, peerAddress), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "bool get_secure() const property", asMETHOD(T, secure), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "void init(int af)", asMETHOD(T, init), asCALL_THISCALL);
}
template <class T> void RegisterStreamSocket(asIScriptEngine* engine, const std::string& type) {
	RegisterSocket<T>(engine, type);
	if constexpr(!std::is_same_v<T, WebSocket>) {
		engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const socket_address&in address)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const SocketAddress&>)), asCALL_CDECL);
		engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ f(const spec::ip_address_family family)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, SocketAddress::Family>)), asCALL_CDECL);
		engine->RegisterObjectMethod(type.c_str(), "void connect(const socket_address&in address)", asMETHODPR(T, connect, (const SocketAddress&), void), asCALL_THISCALL);
		engine->RegisterObjectMethod(type.c_str(), "void connect(const socket_address&in address, const timespan&in timeout)", asMETHODPR(T, connect, (const SocketAddress&, const Timespan&), void), asCALL_THISCALL);
		engine->RegisterObjectMethod(type.c_str(), "void connect_nonblocking(const socket_address&in address)", asMETHOD(T, connectNB), asCALL_THISCALL);
		engine->RegisterObjectMethod(type.c_str(), "bool bind(const socket_address&in address, bool reuse_address = false, bool IPv6_only = false)", asFUNCTION(socket_bind<T>), asCALL_CDECL_OBJFIRST);
	}
	engine->RegisterObjectMethod(type.c_str(), "void shutdown_receive()", asMETHOD(T, shutdownReceive), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int shutdown_send()", asMETHOD(T, shutdownSend), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int shutdown()", asMETHODPR(T, shutdown, (), int), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), "int send_bytes(const string&in data, int flags = 0)", asFUNCTION(socket_send_bytes<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "string receive_bytes(int length, int flags = 0)", asFUNCTION(socket_receive_bytes<T>), asCALL_CDECL_OBJFIRST);
	// Two registrations rather than default arguments, with which receive_bytes(100) would be ambiguous.
	engine->RegisterObjectMethod(type.c_str(), "string receive_bytes()", asFUNCTION(socket_receive_available<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "string receive_bytes(int flags, const timespan&in timeout)", asFUNCTION(socket_receive_bytes_buf<T>), asCALL_CDECL_OBJFIRST);
}
void RegisterDialogSocket(asIScriptEngine* engine) {
	RegisterStreamSocket<dialog_socket>(engine, "dialog_socket");
	engine->RegisterObjectBehaviour("dialog_socket", asBEHAVE_FACTORY, "dialog_socket@ f(const stream_socket&in sock)", asFUNCTION((angelscript_refcounted_factory<dialog_socket, const StreamSocket&>)), asCALL_CDECL);
	engine->RegisterObjectMethod("dialog_socket", "void start_tls(const string&in host_name)", asMETHOD(dialog_socket, start_tls), asCALL_THISCALL);
	engine->RegisterObjectMethod("dialog_socket", "void send_message(const string&in message)", asMETHOD(dialog_socket, send_message), asCALL_THISCALL);
	engine->RegisterObjectMethod("dialog_socket", "bool receive_message(string&out message, const timespan&in timeout = 0)", asMETHOD(dialog_socket, receive_message), asCALL_THISCALL);
	engine->RegisterObjectMethod("dialog_socket", "int receive_status(string&out message, const timespan&in timeout = 0)", asMETHOD(dialog_socket, receive_status), asCALL_THISCALL);
	engine->RegisterObjectMethod("dialog_socket", "bool get_eof() const property", asMETHOD(dialog_socket, get_eof), asCALL_THISCALL);
	engine->RegisterObjectMethod("dialog_socket", "void set_max_message_size(uint size) property", asMETHOD(dialog_socket, set_max_message_size), asCALL_THISCALL);
	engine->RegisterObjectMethod("dialog_socket", "uint get_max_message_size() const property", asMETHOD(dialog_socket, get_max_message_size), asCALL_THISCALL);
}
void RegisterWebSocket(asIScriptEngine* engine) {
	engine->RegisterEnum("web_socket_mode");
	engine->RegisterEnumValue("web_socket_mode", "WS_SERVER", WebSocket::WS_SERVER);
	engine->RegisterEnumValue("web_socket_mode", "WS_CLIENT", WebSocket::WS_CLIENT);
	engine->RegisterEnum("web_socket_frame_flags");
	engine->RegisterEnumValue("web_socket_frame_flags", "WS_FRAME_FLAG_FIN", WebSocket::FRAME_FLAG_FIN);
	engine->RegisterEnum("web_socket_frame_opcodes");
	engine->RegisterEnumValue("web_socket_frame_opcodes", "WS_FRAME_OP_CONT", WebSocket::FRAME_OP_CONT);
	engine->RegisterEnumValue("web_socket_frame_opcodes", "WS_FRAME_OP_TEXT", WebSocket::FRAME_OP_TEXT);
	engine->RegisterEnumValue("web_socket_frame_opcodes", "WS_FRAME_OP_BINARY", WebSocket::FRAME_OP_BINARY);
	engine->RegisterEnumValue("web_socket_frame_opcodes", "WS_FRAME_OP_CLOSE", WebSocket::FRAME_OP_CLOSE);
	engine->RegisterEnumValue("web_socket_frame_opcodes", "WS_FRAME_OP_PING", WebSocket::FRAME_OP_PING);
	engine->RegisterEnumValue("web_socket_frame_opcodes", "WS_FRAME_OP_PONG", WebSocket::FRAME_OP_PONG);
	engine->RegisterEnumValue("web_socket_frame_opcodes", "WS_FRAME_OP_BITMASK", WebSocket::FRAME_OP_BITMASK);
	engine->RegisterEnumValue("web_socket_frame_opcodes", "WS_FRAME_OP_SETRAW", WebSocket::FRAME_OP_SETRAW);
	engine->RegisterEnum("web_socket_send_flags");
	engine->RegisterEnumValue("web_socket_send_flags", "WS_FRAME_TEXT", WebSocket::FRAME_TEXT);
	engine->RegisterEnumValue("web_socket_send_flags", "WS_FRAME_BINARY", WebSocket::FRAME_BINARY);
	engine->RegisterEnum("web_socket_status_codes");
	engine->RegisterEnumValue("web_socket_status_codes", "WS_NORMAL_CLOSE", WebSocket::WS_NORMAL_CLOSE);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_ENDPOINT_GOING_AWAY", WebSocket::WS_ENDPOINT_GOING_AWAY);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_PROTOCOL_ERROR", WebSocket::WS_PROTOCOL_ERROR);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_PAYLOAD_NOT_ACCEPTABLE", WebSocket::WS_PAYLOAD_NOT_ACCEPTABLE);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_RESERVED", WebSocket::WS_RESERVED);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_RESERVED_NO_STATUS_CODE", WebSocket::WS_RESERVED_NO_STATUS_CODE);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_RESERVED_ABNORMAL_CLOSE", WebSocket::WS_RESERVED_ABNORMAL_CLOSE);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_MALFORMED_PAYLOAD", WebSocket::WS_MALFORMED_PAYLOAD);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_POLICY_VIOLATION", WebSocket::WS_POLICY_VIOLATION);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_PAYLOAD_TOO_BIG", WebSocket::WS_PAYLOAD_TOO_BIG);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_EXTENSION_REQUIRED", WebSocket::WS_EXTENSION_REQUIRED);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_UNEXPECTED_CONDITION", WebSocket::WS_UNEXPECTED_CONDITION);
	engine->RegisterEnumValue("web_socket_status_codes", "WS_RESERVED_TLS_FAILURE", WebSocket::WS_RESERVED_TLS_FAILURE);
	engine->RegisterEnum("web_socket_error_codes");
	engine->RegisterEnumValue("web_socket_error_codes", "WS_ERR_NO_HANDSHAKE", WebSocket::WS_ERR_NO_HANDSHAKE);
	engine->RegisterEnumValue("web_socket_error_codes", "WS_ERR_HANDSHAKE_NO_VERSION", WebSocket::WS_ERR_HANDSHAKE_NO_VERSION);
	engine->RegisterEnumValue("web_socket_error_codes", "WS_ERR_HANDSHAKE_UNSUPPORTED_VERSION", WebSocket::WS_ERR_HANDSHAKE_UNSUPPORTED_VERSION);
	engine->RegisterEnumValue("web_socket_error_codes", "WS_ERR_HANDSHAKE_NO_KEY", WebSocket::WS_ERR_HANDSHAKE_NO_KEY);
	engine->RegisterEnumValue("web_socket_error_codes", "WS_ERR_HANDSHAKE_ACCEPT", WebSocket::WS_ERR_HANDSHAKE_ACCEPT);
	engine->RegisterEnumValue("web_socket_error_codes", "WS_ERR_UNAUTHORIZED", WebSocket::WS_ERR_UNAUTHORIZED);
	engine->RegisterEnumValue("web_socket_error_codes", "WS_ERR_PAYLOAD_TOO_BIG", WebSocket::WS_ERR_PAYLOAD_TOO_BIG);
	engine->RegisterEnumValue("web_socket_error_codes", "WS_ERR_INCOMPLETE_FRAME", WebSocket::WS_ERR_INCOMPLETE_FRAME);
	RegisterStreamSocket<WebSocket>(engine, "web_socket");
	engine->RegisterObjectBehaviour("web_socket", asBEHAVE_FACTORY, "web_socket@ s(http_client& cs, http_request& request, http_response& response)", asFUNCTION((angelscript_refcounted_factory<WebSocket, HTTPClientSession&, HTTPRequest&, HTTPResponse&>)), asCALL_CDECL);
	engine->RegisterObjectBehaviour("web_socket", asBEHAVE_FACTORY, "web_socket@ s(http_client& cs, http_request& request, http_response& response, http_credentials& credentials)", asFUNCTION((angelscript_refcounted_factory<WebSocket, HTTPClientSession&, HTTPRequest&, HTTPResponse&, HTTPCredentials&>)), asCALL_CDECL);
	engine->RegisterObjectMethod("web_socket", "int shutdown(uint16 status_code, const string&in status_message = \"\")", asMETHODPR(WebSocket, shutdown, (uint16_t, const string&), int), asCALL_THISCALL);
	engine->RegisterObjectMethod("web_socket", "int send_frame(const string&in data, int flags = WS_FRAME_TEXT)", asFUNCTION(websocket_send_frame), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("web_socket", "string receive_frame(int&out flags)", asFUNCTION(websocket_receive_frame), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("web_socket", "web_socket_mode get_mode() const property", asMETHOD(WebSocket, mode), asCALL_THISCALL);
	engine->RegisterObjectMethod("web_socket", "void set_max_payload_size(int size) property", asMETHOD(WebSocket, setMaxPayloadSize), asCALL_THISCALL);
	engine->RegisterObjectMethod("web_socket", "int get_max_payload_size() const property", asMETHOD(WebSocket, getMaxPayloadSize), asCALL_THISCALL);
}
void RegisterServerSocket(asIScriptEngine* engine) {
	RegisterSocket<ServerSocket>(engine, "server_socket");
	engine->RegisterObjectBehaviour("server_socket", asBEHAVE_FACTORY, "server_socket@ f()", asFUNCTION(server_socket_factory), asCALL_CDECL);
	engine->RegisterObjectMethod("server_socket", "void set_certificate(tls_certificate@+ certificate) property", asFUNCTION(server_socket_set_certificate), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("server_socket", "tls_certificate@ get_certificate() const property", asFUNCTION(server_socket_get_certificate), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("server_socket", asBEHAVE_FACTORY, "server_socket@ f(const socket_address&in address, int backlog = 64)", asFUNCTION(server_socket_listening_factory), asCALL_CDECL);
	engine->RegisterObjectMethod("server_socket", "bool bind(const socket_address&in address, bool reuse_address = false, bool IPv6_only = false)", asFUNCTION(server_socket_bind), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("server_socket", "void listen(int backlog = 64)", asMETHOD(ServerSocket, listen), asCALL_THISCALL);
	engine->RegisterObjectMethod("server_socket", "stream_socket@ accept(const timespan&in timeout = 0)", asFUNCTION(server_socket_accept), asCALL_CDECL_OBJFIRST);
}
// Joins or leaves a multicast group. The addresses of local interfaces are used directly rather than Poco::Net::MulticastSocket, which would use the first interface it finds instead of the one that the system prefers.
static unsigned int multicast_interface_index(const IPAddress& local) {
	if (local.isWildcard()) return 0; // The system decides.
	if (local.family() != AddressFamily::IPv6 || !local.scope()) throw InvalidArgumentException("an interface for IPv6 multicast must be given as an address with a scope, such as fe80::1%3");
	return local.scope();
}
static void datagram_socket_multicast_membership(DatagramSocket& sock, const IPAddress& group, const IPAddress& local, bool join) {
	if (!group.isMulticast()) throw InvalidArgumentException("not a multicast address", group.toString());
	if (group.family() == AddressFamily::IPv6) {
		ipv6_mreq request;
		memcpy(&request.ipv6mr_multiaddr, group.addr(), sizeof(request.ipv6mr_multiaddr));
		request.ipv6mr_interface = multicast_interface_index(local);
		sock.impl()->setRawOption(IPPROTO_IPV6, join ? IPV6_JOIN_GROUP : IPV6_LEAVE_GROUP, &request, sizeof(request));
		return;
	}
	ip_mreq request;
	memset(&request, 0, sizeof(request)); // The system decides about the interface.
	memcpy(&request.imr_multiaddr, group.addr(), sizeof(request.imr_multiaddr));
	if (!local.isWildcard()) {
		if (local.family() != AddressFamily::IPv4) throw InvalidArgumentException("the interface and the group must be of the same family");
		memcpy(&request.imr_interface, local.addr(), sizeof(request.imr_interface));
	}
	sock.impl()->setRawOption(IPPROTO_IP, join ? IP_ADD_MEMBERSHIP : IP_DROP_MEMBERSHIP, &request, sizeof(request));
}
void datagram_socket_join_group(DatagramSocket& sock, const IPAddress& group, const IPAddress& local) { datagram_socket_multicast_membership(sock, group, local, true); }
void datagram_socket_leave_group(DatagramSocket& sock, const IPAddress& group, const IPAddress& local) { datagram_socket_multicast_membership(sock, group, local, false); }
void datagram_socket_set_multicast_interface(DatagramSocket& sock, const IPAddress& local) {
	if (sock.address().family() == AddressFamily::IPv6) sock.setOption(IPPROTO_IPV6, IPV6_MULTICAST_IF, multicast_interface_index(local));
	else {
		if (local.family() != AddressFamily::IPv4) throw InvalidArgumentException("the interface and the socket must be of the same family");
		sock.setOption(IPPROTO_IP, IP_MULTICAST_IF, local);
	}
}
#ifdef _WIN32
typedef DWORD ipv4_multicast_option;
#else
typedef unsigned char ipv4_multicast_option;
#endif
void datagram_socket_set_multicast_option(DatagramSocket& sock, int option4, int option6, unsigned int value) {
	if (sock.address().family() == AddressFamily::IPv6) sock.setOption(IPPROTO_IPV6, option6, value);
	else {
		ipv4_multicast_option v = value;
		sock.impl()->setRawOption(IPPROTO_IP, option4, &v, sizeof(v));
	}
}
unsigned int datagram_socket_get_multicast_option(const DatagramSocket& sock, int option4, int option6) {
	if (sock.address().family() == AddressFamily::IPv6) {
		unsigned int value = 0;
		sock.getOption(IPPROTO_IPV6, option6, value);
		return value;
	}
	ipv4_multicast_option value = 0;
	poco_socklen_t length = sizeof(value);
	sock.impl()->getRawOption(IPPROTO_IP, option4, &value, length);
	return value;
}
void datagram_socket_set_multicast_loopback(DatagramSocket& sock, bool enabled) { datagram_socket_set_multicast_option(sock, IP_MULTICAST_LOOP, IPV6_MULTICAST_LOOP, enabled ? 1 : 0); }
bool datagram_socket_get_multicast_loopback(const DatagramSocket& sock) { return datagram_socket_get_multicast_option(sock, IP_MULTICAST_LOOP, IPV6_MULTICAST_LOOP) != 0; }
void datagram_socket_set_multicast_ttl(DatagramSocket& sock, unsigned int ttl) {
	if (ttl > 255) throw InvalidArgumentException("the time to live of a datagram must be between 0 and 255");
	datagram_socket_set_multicast_option(sock, IP_MULTICAST_TTL, IPV6_MULTICAST_HOPS, ttl);
}
unsigned int datagram_socket_get_multicast_ttl(const DatagramSocket& sock) { return datagram_socket_get_multicast_option(sock, IP_MULTICAST_TTL, IPV6_MULTICAST_HOPS); }
void RegisterDatagramSocket(asIScriptEngine* engine) {
	RegisterSocket<DatagramSocket>(engine, "datagram_socket");
	engine->RegisterObjectBehaviour("datagram_socket", asBEHAVE_FACTORY, "datagram_socket@ f(const spec::ip_address_family family)", asFUNCTION((angelscript_refcounted_factory<DatagramSocket, SocketAddress::Family>)), asCALL_CDECL);
	engine->RegisterObjectBehaviour("datagram_socket", asBEHAVE_FACTORY, "datagram_socket@ f(const socket_address&in address, bool reuse_address = false, bool IPv6_only = false)", asFUNCTION(datagram_socket_bound_factory), asCALL_CDECL);
	engine->RegisterObjectMethod("datagram_socket", "bool bind(const socket_address&in address, bool reuse_address = false, bool IPv6_only = false)", asFUNCTION(datagram_socket_bind), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "void connect(const socket_address&in address)", asMETHOD(DatagramSocket, connect), asCALL_THISCALL);
	engine->RegisterObjectMethod("datagram_socket", "int send_bytes(const string&in data, int flags = 0)", asFUNCTION(socket_send_bytes<DatagramSocket>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "int send_to(const string&in data, const socket_address&in address, int flags = 0)", asFUNCTION(datagram_socket_send_to), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "bool receive_from(string&out data, socket_address&out address, const timespan&in timeout = 0)", asFUNCTION(datagram_socket_receive_from), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "void set_broadcast(bool flag) property", asMETHOD(DatagramSocket, setBroadcast), asCALL_THISCALL);
	engine->RegisterObjectMethod("datagram_socket", "bool get_broadcast() const property", asMETHOD(DatagramSocket, getBroadcast), asCALL_THISCALL);
	engine->RegisterObjectMethod("datagram_socket", "void join_multicast_group(const spec::ip_address&in group, const spec::ip_address&in local = spec::ip_address())", asFUNCTION(datagram_socket_join_group), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "void leave_multicast_group(const spec::ip_address&in group, const spec::ip_address&in local = spec::ip_address())", asFUNCTION(datagram_socket_leave_group), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "void set_multicast_interface(const spec::ip_address&in local) property", asFUNCTION(datagram_socket_set_multicast_interface), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "void set_multicast_loopback(bool enabled) property", asFUNCTION(datagram_socket_set_multicast_loopback), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "bool get_multicast_loopback() const property", asFUNCTION(datagram_socket_get_multicast_loopback), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "void set_multicast_ttl(uint ttl) property", asFUNCTION(datagram_socket_set_multicast_ttl), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datagram_socket", "uint get_multicast_ttl() const property", asFUNCTION(datagram_socket_get_multicast_ttl), asCALL_CDECL_OBJFIRST);
}
void RegisterDNS(asIScriptEngine* engine) {
	engine->RegisterObjectType("dns_host_entry", sizeof(HostEntry), asOBJ_VALUE | asGetTypeTraits<HostEntry>());
	engine->RegisterObjectBehaviour("dns_host_entry", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(generic_construct<HostEntry>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("dns_host_entry", asBEHAVE_CONSTRUCT, "void f(const dns_host_entry&in other)", asFUNCTION(generic_copy_construct<HostEntry>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("dns_host_entry", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(generic_destruct<HostEntry>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("dns_host_entry", "dns_host_entry& opAssign(const dns_host_entry&in e)", asMETHOD(HostEntry, operator=), asCALL_THISCALL);
	engine->RegisterObjectMethod("dns_host_entry", "const string& get_name() const property", asMETHOD(HostEntry, name), asCALL_THISCALL);
	engine->RegisterObjectMethod("dns_host_entry", "string[]@ get_aliases() const", asFUNCTION(host_entry_get_aliases), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("dns_host_entry", "spec::ip_address[]@ get_addresses() const", asFUNCTION(host_entry_get_addresses), asCALL_CDECL_OBJFIRST);
	engine->RegisterGlobalFunction("dns_host_entry dns_resolve(const string&in address)", asFUNCTION(DNS::resolve), asCALL_CDECL);
	engine->RegisterGlobalFunction("spec::ip_address dns_resolve_single(const string&in address)", asFUNCTION(DNS::resolveOne), asCALL_CDECL);
	engine->RegisterGlobalFunction("dns_host_entry system_dns_host_entry()", asFUNCTION(DNS::thisHost), asCALL_CDECL);
}

// Server certificate verification for all Poco NetSSL client connections. Enabled by default on desktop platforms; disabled by default on Android/iOS where OpenSSL has no standard system CA path.
#if defined(__ANDROID__) || (defined(__APPLE__) && defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE)
static std::atomic<bool> g_ssl_verify_certificates(false);
#else
static std::atomic<bool> g_ssl_verify_certificates(true);
#endif

// NVGT's mid-level HTTP. This wraps the various Poco HTTP classes into a convenient asynchronous interface.
class http : public RefCountedObject, Runnable, public SynchronizedObject {
	HTTPClientSession* _session; // Kept between requests if keepalive is enabled.
	bool _session_verified; // Whether certificates were being checked when _session was created.
	HTTPRequest _request;
	HTTPResponse _response;
	HTTPCredentials _creds;
	UUID _uuid;
	string _request_body, _response_body, _user_agent;
	Thread worker;
	URI _url;
	last_error _error; // Why the last request got no response.
	bool _error_reported; // Whether the script's thread already recorded _error.
	streamsize _bytes_downloaded;
	atomic<bool> _keepalive;
	atomic<unsigned int> _max_retries, _retry_delay, _connect_timeout, _send_timeout, _receive_timeout, _keepalive_timeout;
	static bool same_origin(const URI& a, const URI& b) { return a.getScheme() == b.getScheme() && a.getPort() == b.getPort() && icompare(a.getHost(), b.getHost()) == 0; }
	// Credentials belong to the scheme, host and port they were given for. Call once a redirect leads elsewhere; they aren't used again even if a later redirect leads back.
	void forget_credentials() {
		_creds.clear();
		for (const char* header : {"Authorization", "Proxy-Authorization", "Cookie"}) _request.erase(header);
	}
	static bool is_redirect(int status) { return status == HTTPResponse::HTTP_MOVED_PERMANENTLY || status == HTTPResponse::HTTP_FOUND || status == HTTPResponse::HTTP_SEE_OTHER || status == HTTPResponse::HTTP_TEMPORARY_REDIRECT || status == HTTPResponse::HTTP_PERMANENT_REDIRECT; }
	// If the response is a redirect, points the request at its target as RFC 9110 and browsers do. Returns false if the response should be given to the script instead.
	bool redirect() {
		const int status = _response.getStatus();
		if (!is_redirect(status) || !_response.has("Location")) return false;
		URI target = _url;
		if (target.getPath().empty()) target.setPath("/"); // Otherwise a relative path resolves to one without a slash.
		try {
			string location = _response.get("Location");
			if (location.starts_with("//")) location = _url.getScheme() + ":" + location; // Poco takes the host of such a reference for a path.
			target.resolve(location);
		} catch (SyntaxException&) { return false; }
		if (target.getScheme() != "http" && target.getScheme() != "https" || target.getHost().empty()) return false;
		const string method = _request.getMethod();
		const bool drop_body = status == HTTPResponse::HTTP_SEE_OTHER || status != HTTPResponse::HTTP_TEMPORARY_REDIRECT && status != HTTPResponse::HTTP_PERMANENT_REDIRECT && method == HTTPRequest::HTTP_POST;
		if (!drop_body && !_request_body.empty() && _url.getScheme() == "https" && target.getScheme() == "http") return false; // What was sent encrypted must not be repeated in the clear.
		if (drop_body) {
			if (method != HTTPRequest::HTTP_HEAD) _request.setMethod(HTTPRequest::HTTP_GET);
			_request_body.clear();
			for (const char* header : {"Content-Length", "Content-Type", "Content-Encoding", "Content-Language", "Content-Location", "Transfer-Encoding", "Expect"}) _request.erase(header);
		}
		if (!same_origin(target, _url)) forget_credentials();
		_url = target;
		return true;
	}
	void close_session() {
		delete _session;
		_session = nullptr;
	}
	// Whether the open connection can carry a request to _url.
	bool can_reuse_session() {
		if (!_session || !_keepalive || !_session->connected()) return false;
		if (_session->secure() != (_url.getScheme() == "https") || _session->getPort() != _url.getPort() || icompare(_session->getHost(), _url.getHost()) != 0) return false;
		if (_session->secure() && g_ssl_verify_certificates && !_session_verified) return false;
		try {
			Buffer<char> leftover(0);
			_session->drainBuffer(leftover);
			// Nothing should arrive on an idle connection, so if it's readable the server has closed it or sent something that doesn't belong to the next response.
			return leftover.empty() && !_session->socket().poll(Timespan(0), Socket::SELECT_READ | Socket::SELECT_ERROR);
		} catch (Exception&) { return false; }
	}
	// Whether the server left the connection open after a response that was read from the given stream to its end.
	bool response_finished(const std::istream& istr) const {
		return istr.eof() && !istr.bad() && !_session->networkException() && _response.getKeepAlive() && _response.getStatus() >= 200 && _request.getMethod() != HTTPRequest::HTTP_CONNECT;
	}
	// Whether the server can receive the request twice without harm.
	bool is_repeatable() const {
		if (!_request_body.empty()) return false;
		for (const string& method : {HTTPRequest::HTTP_GET, HTTPRequest::HTTP_HEAD, HTTPRequest::HTTP_PUT, HTTPRequest::HTTP_DELETE, HTTPRequest::HTTP_OPTIONS, HTTPRequest::HTTP_TRACE}) {
			if (_request.getMethod() == method) return true;
		}
		return false;
	}
	void report_error() {
		ScopedLock lock(*this);
		if (_error.code == LAST_ERROR_NONE || _error_reported) return;
		_error_reported = true;
		set_last_error(_error);
	}
	// Cancels the request and clears it and its response.
	void clear() {
		if (worker.isRunning()) {
			notify();
			worker.join();
		}
		_request_body = _response_body = "";
		_creds.clear();
		_request = HTTPRequest(HTTPMessage::HTTP_1_1);
		_request.setContentLength(0);
		_request.set("User-Agent", _user_agent);
		_response.clear();
		_bytes_downloaded = 0;
		_error = last_error();
		_error_reported = false;
		tryWait(0); // Try making sure the event is not signaled.
	}
public:
	http() : _session(nullptr), _session_verified(false), _uuid(UUIDGenerator::defaultGenerator().createOne()), _bytes_downloaded(0), _error_reported(false), _max_retries(10), _retry_delay(0), _keepalive(false), _connect_timeout(30000), _send_timeout(60000), _receive_timeout(60000),  _keepalive_timeout(10000) { set_user_agent(); }
	bool request(const string& method, const URI& url, const NameValueCollection* headers, const string& body, const HTTPCredentials* creds = nullptr) {
		if (worker.isRunning()) {
			set_last_error(LAST_ERROR_INVALID_STATE, "the previous request is still running");
			return false;
		}
		if (url.getScheme() != "http" && url.getScheme() != "https") {
			set_last_error(LAST_ERROR_NOT_SUPPORTED, "the address must begin with http:// or https://");
			return false;
		}
		ScopedLock lock(*this);
		clear();
		_request.setMethod(method);
		_request.setContentLength(body.length());
		_url = url;
		if (creds) {
			_creds.setHost(creds->getHost());
			_creds.setUsername(creds->getUsername());
			_creds.setPassword(creds->getPassword());
		}
		if (!url.getUserInfo().empty()) _creds.fromURI(url);
		_request_body = body;
		if (headers) {
			for (const auto& header : *headers) _request.set(header.first, header.second);
		}
		worker.start(*this);
		return true;
	}
	~http() { reset(); }
	void reset(bool configuration = false) {
		clear();
		close_session();
		if (configuration) { // Every request resets the previous one, so the settings a script chose must only be reset when asked.
			_max_retries = 10;
			_retry_delay = 0;
			_keepalive = false;
			_connect_timeout = 30000;
			_send_timeout = _receive_timeout = 60000;
			_keepalive_timeout = 10000;
		}
	}
	bool get(const URI& url, const NameValueCollection* headers, const HTTPCredentials* creds = nullptr) { return request(HTTPRequest::HTTP_GET, url, headers, "", creds); }
	bool head(const URI& url, const NameValueCollection* headers, const HTTPCredentials* creds = nullptr) { return request(HTTPRequest::HTTP_HEAD, url, headers, "", creds); }
	bool post(const URI& url, const string& body, const NameValueCollection* headers = nullptr, const HTTPCredentials* creds = nullptr) { return request(HTTPRequest::HTTP_POST, url, headers, body, creds); }
	bool put(const URI& url, const string& body, const NameValueCollection* headers = nullptr, const HTTPCredentials* creds = nullptr) { return request(HTTPRequest::HTTP_PUT, url, headers, body, creds); }
	bool options(const URI& url, const string& body, const NameValueCollection* headers = nullptr, const HTTPCredentials* creds = nullptr) { return request(HTTPRequest::HTTP_OPTIONS, url, headers, body, creds); }
	bool delete_(const URI& url, const string& body, const NameValueCollection* headers = nullptr, const HTTPCredentials* creds = nullptr) { return request(HTTPRequest::HTTP_DELETE, url, headers, body, creds); }
	bool trace(const URI& url, const string& body, const NameValueCollection* headers = nullptr, const HTTPCredentials* creds = nullptr) { return request(HTTPRequest::HTTP_TRACE, url, headers, body, creds); }
	bool connect(const URI& url, const string& body, const NameValueCollection* headers = nullptr, const HTTPCredentials* creds = nullptr) { return request(HTTPRequest::HTTP_CONNECT, url, headers, body, creds); }
	bool patch(const URI& url, const string& body, const NameValueCollection* headers = nullptr, const HTTPCredentials* creds = nullptr) { return request(HTTPRequest::HTTP_PATCH, url, headers, body, creds); }
	void run() {
		bool authorize = false, keep_session = false;
		int tries = _max_retries;
		string download_buffer(1024 * 32, '\0'); // Should the user be able to configure this, larger buffer = faster download?
		while (tries && !tryWait(_retry_delay)) {
			tries--;
			bool reused = false;
			try {
				string path = _url.getPathAndQuery();
				if (path.empty()) path = "/";
				HTTPRequest req(_request);
				HTTPResponse tmp_response = _response;
				{
					ScopedLock lock(*this);
					const bool secure = _url.getScheme() == "https";
					string host = _url.getHost();
					if (host.find(':') != string::npos) host = "[" + host + "]"; // IPv6
					if (_url.getPort() != (secure ? HTTPSClientSession::HTTPS_PORT : HTTPSession::HTTP_PORT)) host += format(":%hu", _url.getPort());
					req.setHost(host);
					req.setURI(path);
					if (req.hasContentLength() && req.getContentType() == HTTPMessage::UNKNOWN_CONTENT_TYPE) req.setContentType("application/x-www-form-urlencoded"); // There is no length once a redirect dropped the body.
					reused = can_reuse_session();
					if (!reused) {
						close_session();
						_session_verified = g_ssl_verify_certificates;
						_session = secure ? new HTTPSClientSession(_url.getHost(), _url.getPort()) : new HTTPClientSession(_url.getHost(), _url.getPort());
					}
					if (authorize) _creds.authenticate(req, tmp_response);
					_session->setKeepAlive(_keepalive);
					_session->setTimeout(_connect_timeout * 1000, _send_timeout * 1000, _receive_timeout * 1000);
					_session->setKeepAliveTimeout(_keepalive_timeout * 1000);
					if (reused) { // The session only applies its timeouts when it connects.
						_session->socket().setSendTimeout(_session->getSendTimeout());
						_session->socket().setReceiveTimeout(_session->getReceiveTimeout());
					}
				}
				std::ostream& ostr = _session->sendRequest(req);
				if (tryWait(0)) break;
				ostr << _request_body;
				std::istream& istr = _session->receiveResponse(tmp_response);
				reused = false; // It works, so later errors have another cause.
				{
					ScopedLock lock(*this);
					_response = tmp_response;
					if (redirect()) {
						_error = {LAST_ERROR_NETWORK, "the server redirects too often"}; // Forgotten if there is a response in the end.
						authorize = false;
						close_session();
						continue;
					} else if (_response.getStatus() == HTTPResponse::HTTP_UNAUTHORIZED && !authorize && !_creds.empty()) {
						authorize = true;
						NullOutputStream null;
						StreamCopier::copyStream(istr, null);
						if (!response_finished(istr)) close_session();
						continue;
					}
					_error = last_error();
				};
				while (istr.good() && !tryWait(0)) {
					istr.read(download_buffer.data(), download_buffer.size());
					streamsize count = istr.gcount();
					ScopedLock lock(*this);
					_response_body.append(download_buffer.data(), count);
					_bytes_downloaded += count;
				}
				keep_session = _keepalive && response_finished(istr);
				break;
			} catch(Exception& e) { // A network error uses up one of the tries and the request is sent again after the retry delay, throwing away whatever part of the body arrived so it isn't duplicated.
				close_session();
				if (reused && is_repeatable()) tries++; // The server closed the idle connection just as the request was sent, which isn't a failure of the request.
				ScopedLock lock(*this);
				_error = describe_exception(e);
				_response_body.clear();
				_bytes_downloaded = 0;
				if (dynamic_cast<SSLContextException*>(&e) || dynamic_cast<InvalidCertificateException*>(&e) || dynamic_cast<CertificateValidationException*>(&e) || (dynamic_cast<SSLException*>(&e) && toLower(e.displayText()).find("certificate") != string::npos)) break; // A rejected certificate or broken TLS setup would only fail the same way again. Poco reports a certificate rejected during the handshake as SSLConnectionUnexpectedlyClosedException, the same as a dropped connection that is worth retrying, so only the message, such as "certificate verify failed", tells them apart.
			}
		}
		if (!keep_session) close_session();
	}
	HTTPResponse* get_response_headers() {
		ScopedLock lock(*this);
		return angelscript_refcounted_factory<HTTPResponse, const HTTPResponse&>(_response);
	}
	string operator[](const string& key) {
		ScopedLock lock(*this);
		return _response[key];
	}
	string get_response_body() {
		ScopedLock lock(*this);
		string r;
		r.swap(_response_body);
		return r;
	}
	int get_status_code() {
		ScopedLock lock(*this);
		if (_response.empty()) return 0;
		return _response.getStatus();
	}
	float get_progress() {
		ScopedLock lock(*this);
		if (_response.empty()) return 0;
		else if (!_response.hasContentLength()) return -1;
		else if (_response.getContentLength() < 1) return 1;
		return float(_bytes_downloaded) / _response.getContentLength();
	}
	URI get_url() {
		ScopedLock lock(*this);
		return _url;
	}
	const UUID& get_uuid() const { return _uuid; }
	string get_user_agent() const { return _user_agent; }
	void set_user_agent(const string& agent = "") {
		if (agent.empty()) _user_agent = "nvgt " + NVGT_VERSION;
		else _user_agent = agent;
	}
	unsigned int get_max_retries() const { return _max_retries; }
	void set_max_retries(unsigned int retries) { _max_retries = retries; }
	unsigned int get_retry_delay() const { return _retry_delay; }
	void set_retry_delay(unsigned int delay = 0) { _retry_delay = delay; }
	bool get_keepalive() const { return _keepalive; }
	void set_keepalive(bool enabled) { _keepalive = enabled; }
	unsigned int get_connect_timeout() const { return _connect_timeout; }
	void set_connect_timeout(unsigned int timeout) { _connect_timeout = timeout; }
	unsigned int get_send_timeout() const { return _send_timeout; }
	void set_send_timeout(unsigned int timeout) { _send_timeout = timeout; }
	unsigned int get_receive_timeout() const { return _receive_timeout; }
	void set_receive_timeout(unsigned int timeout) { _receive_timeout = timeout; }
	unsigned int get_keepalive_timeout() const { return _keepalive_timeout; }
	void set_keepalive_timeout(unsigned int timeout) { _keepalive_timeout = timeout; }
	void wait() {
		if (worker.isRunning()) worker.join();
		report_error();
	}
	bool is_complete() {
		if (worker.isRunning() && !worker.tryJoin(0)) return false;
		report_error();
		return true;
	}
	int get_error_code() {
		ScopedLock lock(*this);
		return worker.isRunning() ? int(LAST_ERROR_NONE) : _error.code; // Until then there may be another try.
	}
	string get_error_text() {
		ScopedLock lock(*this);
		return worker.isRunning() ? "" : _error.text;
	}
	bool is_running() const {
		return worker.isRunning();
	}
};
http* http_factory() { return new http(); }
void RegisterHTTP(asIScriptEngine* engine) {
	engine->RegisterObjectType("http", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("http", asBEHAVE_FACTORY, "http@ f()", asFUNCTION(http_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour("http", asBEHAVE_ADDREF, "void f()", asMETHODPR(http, duplicate, () const, void), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("http", asBEHAVE_RELEASE, "void f()", asMETHODPR(http, release, () const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool get(const spec::uri&in url, const name_value_collection@+ headers = null, const http_credentials@+ creds = null)", asMETHOD(http, get), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool head(const spec::uri&in url, const name_value_collection@+ headers = null, const http_credentials@+ creds = null)", asMETHOD(http, head), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool post(const spec::uri&in url, const string&in body, const name_value_collection@+ headers = null, const http_credentials@+ creds = null)", asMETHOD(http, post), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool put(const spec::uri&in url, const string&in body, const name_value_collection@+ headers = null, const http_credentials@+ creds = null)", asMETHOD(http, put), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool options(const spec::uri&in url, const string&in body, const name_value_collection@+ headers = null, const http_credentials@+ creds = null)", asMETHOD(http, options), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool delete(const spec::uri&in url, const string&in body, const name_value_collection@+ headers = null, const http_credentials@+ creds = null)", asMETHOD(http, delete_), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool trace(const spec::uri&in url, const string&in body, const name_value_collection@+ headers = null, const http_credentials@+ creds = null)", asMETHOD(http, trace), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool connect(const spec::uri&in url, const string&in body, const name_value_collection@+ headers = null, const http_credentials@+ creds = null)", asMETHOD(http, connect), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool patch(const spec::uri&in url, const string&in body, const name_value_collection@+ headers = null, const http_credentials@+ creds = null)", asMETHOD(http, patch), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "http_response@ get_response_headers() property", asMETHOD(http, get_response_headers), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "string get_response_body() property", asMETHOD(http, get_response_body), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "string request()", asMETHOD(http, get_response_body), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "string opIndex(const string&in key)", asMETHOD(http, operator[]), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "spec::uri get_url() property", asMETHOD(http, get_url), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "const uuid& get_uuid() const property", asMETHOD(http, get_uuid), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "float get_progress() property", asMETHOD(http, get_progress), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "int get_status_code() property", asMETHOD(http, get_status_code), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "string get_user_agent() const property", asMETHOD(http, get_user_agent), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void set_user_agent(const string&in agent = \"\") property", asMETHOD(http, set_user_agent), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "uint get_max_retries() const property", asMETHOD(http, get_max_retries), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void set_max_retries(uint retries) property", asMETHOD(http, set_max_retries), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "uint get_retry_delay() const property", asMETHOD(http, get_retry_delay), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void set_retry_delay(uint delay = 0) property", asMETHOD(http, set_retry_delay), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool get_keepalive() const property", asMETHOD(http, get_keepalive), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void set_keepalive(bool enabled) property", asMETHOD(http, set_keepalive), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "uint get_connect_timeout() const property", asMETHOD(http, get_connect_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void set_connect_timeout(uint timeout) property", asMETHOD(http, set_connect_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "uint get_send_timeout() const property", asMETHOD(http, get_send_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void set_send_timeout(uint timeout) property", asMETHOD(http, set_send_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "uint get_receive_timeout() const property", asMETHOD(http, get_receive_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void set_receive_timeout(uint timeout) property", asMETHOD(http, set_receive_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "uint get_keepalive_timeout() const property", asMETHOD(http, get_keepalive_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void set_keepalive_timeout(uint timeout) property", asMETHOD(http, set_keepalive_timeout), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "last_error_code get_error_code() property", asMETHOD(http, get_error_code), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "string get_error_text() property", asMETHOD(http, get_error_text), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool get_complete() property", asMETHOD(http, is_complete), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "bool get_running() property", asMETHOD(http, is_running), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void wait()", asMETHOD(http, wait), asCALL_THISCALL);
	engine->RegisterObjectMethod("http", "void reset(bool configuration = false)", asMETHOD(http, reset), asCALL_THISCALL);
}

// NVGT's highest level HTTP.
string url_request(const string& method, const string& url, const string& data, HTTPResponse* resp) {
	http h;
	bool sent = h.request(method, URI(url), nullptr, data);
	if (sent) h.wait();
	if (resp) {
		if (!sent || h.get_status_code() == 0) resp->setStatusAndReason(HTTPResponse::HTTPStatus(0), ""); // No response arrived, and a default constructed HTTPResponse would otherwise claim 200 OK.
		else {
			HTTPResponse* headers = h.get_response_headers();
			*resp = *headers;
			angelscript_refcounted_release(headers);
		}
	}
	return sent ? h.get_response_body() : "";
}
string url_get(const string& url, HTTPResponse* resp) { return url_request(HTTPRequest::HTTP_GET, url, "", resp); }
string url_post(const string& url, const string& data, HTTPResponse* resp) { return url_request(HTTPRequest::HTTP_POST, url, data, resp); }

class nvgt_certificate_handler : public InvalidCertificateHandler {
public:
	nvgt_certificate_handler() : InvalidCertificateHandler(false) {}
	void onInvalidCertificate(const void* sender, VerificationErrorArgs& args) override {
		args.setIgnoreError(!g_ssl_verify_certificates.load(std::memory_order_relaxed) || tls_is_trusted_by_script(sender, args));
	}
};
static bool get_ssl_verify_certificates() { return g_ssl_verify_certificates.load(std::memory_order_relaxed); }
static void set_ssl_verify_certificates(bool verify) { g_ssl_verify_certificates.store(verify, std::memory_order_relaxed); }

void RegisterInternet(asIScriptEngine* engine) {
	#ifdef _WIN32
		Context::Ptr client_context = new Context(Context::TLS_CLIENT_USE, "");
		client_context->disableProtocols(Context::PROTO_TLSV1_3); // Poco 1.15.4's NetSSL_Win completes TLS 1.3 handshakes but then reads nothing from some servers such as letsencrypt.org and mastodon.social (pocoproject/poco#5452). Its main branch has the fixes, so turn TLS 1.3 back on once a Poco release includes them.
	#else
		Context::Ptr client_context = new Context(Context::TLS_CLIENT_USE, "", Context::VERIFY_RELAXED, 9, true);
	#endif
	SSLManager::instance().initializeClient(NULL, new nvgt_certificate_handler(), client_context);
	FTPStreamFactory::registerFactory();
	HTTPStreamFactory::registerFactory();
	HTTPSStreamFactory::registerFactory();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_DATA);
	map<string, int> http_statuses({
		{"HTTP_CONTINUE", 100}, {"HTTP_SWITCHING_PROTOCOLS", 101}, {"HTTP_PROCESSING", 102}, {"HTTP_OK", 200}, {"HTTP_CREATED", 201}, {"HTTP_ACCEPTED", 202}, {"HTTP_NONAUTHORITATIVE", 203}, {"HTTP_NO_CONTENT", 204}, {"HTTP_RESET_CONTENT", 205}, {"HTTP_PARTIAL_CONTENT", 206}, {"HTTP_MULTI_STATUS", 207}, {"HTTP_ALREADY_REPORTED", 208}, {"HTTP_IM_USED", 226},
		{"HTTP_MULTIPLE_CHOICES", 300}, {"HTTP_MOVED_PERMANENTLY", 301}, {"HTTP_FOUND", 302}, {"HTTP_SEE_OTHER", 303}, {"HTTP_NOT_MODIFIED", 304}, {"HTTP_USE_PROXY", 305}, {"HTTP_TEMPORARY_REDIRECT", 307}, {"HTTP_PERMANENT_REDIRECT", 308},
		{"HTTP_BAD_REQUEST", 400}, {"HTTP_UNAUTHORIZED", 401}, {"HTTP_PAYMENT_REQUIRED", 402}, {"HTTP_FORBIDDEN", 403}, {"HTTP_NOT_FOUND", 404}, {"HTTP_METHOD_NOT_ALLOWED", 405}, {"HTTP_NOT_ACCEPTABLE", 406}, {"HTTP_PROXY_AUTHENTICATION_REQUIRED", 407}, {"HTTP_REQUEST_TIMEOUT", 408}, {"HTTP_CONFLICT", 409}, {"HTTP_GONE", 410}, {"HTTP_LENGTH_REQUIRED", 411}, {"HTTP_PRECONDITION_FAILED", 412}, {"HTTP_REQUEST_ENTITY_TOO_LARGE", 413}, {"HTTP_REQUEST_URI_TOO_LONG", 414}, {"HTTP_UNSUPPORTED_MEDIA_TYPE", 415}, {"HTTP_REQUESTED_RANGE_NOT_SATISFIABLE", 416}, {"HTTP_EXPECTATION_FAILED", 417}, {"HTTP_IM_A_TEAPOT", 418}, {"HTTP_ENCHANCE_YOUR_CALM", 420}, {"HTTP_MISDIRECTED_REQUEST", 421}, {"HTTP_UNPROCESSABLE_ENTITY", 422}, {"HTTP_LOCKED", 423}, {"HTTP_FAILED_DEPENDENCY", 424}, {"HTTP_TOO_EARLY", 425}, {"HTTP_UPGRADE_REQUIRED", 426}, {"HTTP_PRECONDITION_REQUIRED", 428}, {"HTTP_TOO_MANY_REQUESTS", 429}, {"HTTP_REQUEST_HEADER_FIELDS_TOO_LARGE", 431}, {"HTTP_UNAVAILABLE_FOR_LEGAL_REASONS", 451},
		{"HTTP_INTERNAL_SERVER_ERROR", 500}, {"HTTP_NOT_IMPLEMENTED", 501}, {"HTTP_BAD_GATEWAY", 502}, {"HTTP_SERVICE_UNAVAILABLE", 503}, {"HTTP_GATEWAY_TIMEOUT", 504}, {"HTTP_VERSION_NOT_SUPPORTED", 505}, {"HTTP_VARIANT_ALSO_NEGOTIATES", 506}, {"HTTP_INSUFFICIENT_STORAGE", 507}, {"HTTP_LOOP_DETECTED", 508}, {"HTTP_NOT_EXTENDED", 510}, {"HTTP_NETWORK_AUTHENTICATION_REQUIRED", 511}
	});
	engine->RegisterEnum("http_status");
	for (const auto& k : http_statuses) engine->RegisterEnumValue("http_status", k.first.c_str(), k.second);
	engine->RegisterGlobalFunction("const string& http_status_reason(http_status status)", asFUNCTION(HTTPResponse::getReasonForStatus), asCALL_CDECL);
	engine->RegisterGlobalProperty("const string HTTP_1_0", (void*)&HTTPMessage::HTTP_1_0);
	engine->RegisterGlobalProperty("const string HTTP_1_1", (void*)&HTTPMessage::HTTP_1_1);
	engine->RegisterGlobalProperty("const string HTTP_IDENTITY_TRANSFER_ENCODING", (void*)&HTTPMessage::IDENTITY_TRANSFER_ENCODING);
	engine->RegisterGlobalProperty("const string HTTP_CHUNKED_TRANSFER_ENCODING", (void*)&HTTPMessage::CHUNKED_TRANSFER_ENCODING);
	engine->RegisterGlobalProperty("const int HTTP_UNKNOWN_CONTENT_LENGTH", (void*)&HTTPMessage::UNKNOWN_CONTENT_LENGTH);
	engine->RegisterGlobalProperty("const string HTTP_UNKNOWN_CONTENT_TYPE", (void*)&HTTPMessage::UNKNOWN_CONTENT_TYPE);
	engine->RegisterGlobalProperty("const string HTTP_GET", (void*)&HTTPRequest::HTTP_GET);
	engine->RegisterGlobalProperty("const string HTTP_POST", (void*)&HTTPRequest::HTTP_POST);
	engine->RegisterGlobalProperty("const string HTTP_HEAD", (void*)&HTTPRequest::HTTP_HEAD);
	engine->RegisterGlobalProperty("const string HTTP_PUT", (void*)&HTTPRequest::HTTP_PUT);
	engine->RegisterGlobalProperty("const string HTTP_DELETE", (void*)&HTTPRequest::HTTP_DELETE);
	engine->RegisterGlobalProperty("const string HTTP_PATCH", (void*)&HTTPRequest::HTTP_PATCH);
	engine->RegisterGlobalProperty("const string HTTP_OPTIONS", (void*)&HTTPRequest::HTTP_OPTIONS);
	engine->RegisterEnum("ftp_file_type");
	engine->RegisterEnumValue("ftp_file_type", "FTP_FILE_TYPE_TEXT", FTPClientSession::TYPE_TEXT);
	engine->RegisterEnumValue("ftp_file_type", "FTP_FILE_TYPE_BINARY", FTPClientSession::TYPE_BINARY);
	engine->RegisterEnum("socket_type");
	engine->RegisterEnumValue("socket_type", "SOCKET_TYPE_STREAM", Socket::Type::SOCKET_TYPE_STREAM);
	engine->RegisterEnumValue("socket_type", "SOCKET_TYPE_DATAGRAM", Socket::Type::SOCKET_TYPE_DATAGRAM);
	engine->RegisterEnumValue("socket_type", "SOCKET_TYPE_RAW", Socket::Type::SOCKET_TYPE_RAW);
	engine->RegisterEnum("socket_select_mode");
	engine->RegisterEnumValue("socket_select_mode", "SOCKET_SELECT_READ", Socket::SELECT_READ);
	engine->RegisterEnumValue("socket_select_mode", "SOCKET_SELECT_WRITE", Socket::SELECT_WRITE);
	engine->RegisterEnumValue("socket_select_mode", "SOCKET_SELECT_ERROR", Socket::SELECT_ERROR);
	engine->RegisterGlobalFunction(_O("string html_entities_decode(const string&in input)"), asFUNCTION(html_entities_decode), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string url_encode(const string&in url, const string&in reserved = \"\")"), asFUNCTION(url_encode), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string url_decode(const string&in url, bool plus_as_space = true)"), asFUNCTION(url_decode), asCALL_CDECL);
	RegisterNameValueCollection<NameValueCollection>(engine, "name_value_collection");
	RegisterMessageHeader<MessageHeader, NameValueCollection>(engine, "internet_message_header", "name_value_collection");
	RegisterHTTPRequest<HTTPRequest, MessageHeader>(engine, "http_request", "internet_message_header");
	RegisterHTTPResponse<HTTPResponse, MessageHeader>(engine, "http_response", "internet_message_header");
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_NET);
	RegisterHTTPClientSession<HTTPClientSession>(engine, "http_client");
	RegisterHTTPClientSession<HTTPSClientSession>(engine, "https_client");
	engine->RegisterObjectMethod("http_client", "https_client@ opCast()", asFUNCTION((angelscript_refcounted_refcast<HTTPClientSession, HTTPSClientSession>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("https_client", "http_client@ opImplCast()", asFUNCTION((angelscript_refcounted_refcast<HTTPSClientSession, HTTPClientSession>)), asCALL_CDECL_OBJFIRST);
	RegisterHTTPCredentials(engine);
	RegisterIPAddress(engine);
	RegisterFTPClientSession<FTPClientSession>(engine, "ftp_client");
	RegisterSocket<Socket>(engine, "socket");
	RegisterStreamSocket<StreamSocket>(engine, "stream_socket");
	engine->RegisterObjectMethod("stream_socket", "void start_tls(const string&in host_name)", asFUNCTION(stream_socket_start_tls), asCALL_CDECL_OBJFIRST);
	RegisterDialogSocket(engine);
	RegisterTLS(engine);
	RegisterServerSocket(engine);
	RegisterDatagramSocket(engine);
	RegisterWebSocket(engine);
	RegisterDNS(engine);
	RegisterHTTP(engine);
	RegisterHTTPServer(engine);
	engine->RegisterGlobalFunction("string url_request(const string&in method, const string&in url, const string&in data = \"\", http_response&out response = void)", asFUNCTION(url_request), asCALL_CDECL);
	engine->RegisterGlobalFunction("string url_get(const string&in url, http_response&out response = void)", asFUNCTION(url_get), asCALL_CDECL);
	engine->RegisterGlobalFunction("string url_post(const string&in url, const string&in data, http_response&out response = void)", asFUNCTION(url_post), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool get_ssl_verify_certificates() property", asFUNCTION(get_ssl_verify_certificates), asCALL_CDECL);
	engine->RegisterGlobalFunction("void set_ssl_verify_certificates(bool verify) property", asFUNCTION(set_ssl_verify_certificates), asCALL_CDECL);
}
