/* tls.h - certificates and encrypted connections for the servers of NVGT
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

#pragma once

#include <atomic>
#include <deque>
#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <angelscript.h>
#include <Poco/AutoPtr.h>
#include <Poco/DateTime.h>
#include <Poco/RefCountedObject.h>
#include <Poco/Timespan.h>
#include <Poco/Timestamp.h>
#include <Poco/Net/ServerSocketImpl.h>
#include <Poco/Net/StreamSocket.h>
#include <Poco/Net/StreamSocketImpl.h>
#include <Poco/Net/VerificationErrorArgs.h>

// One side of a TLS connection, which only works on memory. Exists once for Schannel and once for OpenSSL.
class tls_engine {
public:
	virtual ~tls_engine() {}
	virtual void feed(const char* data, int size) = 0; // What has arrived from the network.
	// The following append to output what has to be sent, even if they throw an exception.
	virtual bool handshake(std::string& output) = 0; // Returns true once the handshake is complete.
	virtual bool decrypt(std::string& data, std::string& output) = 0; // Returns false once the other side has ended the connection.
	virtual void encrypt(const char* data, int size, std::string& output) = 0;
	virtual void shutdown(std::string& output) = 0;
};

// The certificate of a server with its private key. Never changes, so that any number of connections can use it.
class tls_certificate : public Poco::RefCountedObject {
	struct credentials;
	std::unique_ptr<credentials> _credentials;
	Poco::DateTime _expires;
public:
	// Both take the path of a PEM file or its contents. Without a private key, it's expected next to the certificate.
	tls_certificate(const std::string& certificate, const std::string& private_key, const std::string& password);
	~tls_certificate();
	const Poco::DateTime& get_expires() const { return _expires; }
	bool get_expired() const { return _expires < Poco::DateTime(); }
	std::unique_ptr<tls_engine> create_engine();
};

// The server's side of a connection. Poco's own classes for this aren't used, because on Windows they need a file and leave its private key in the store of the user, and loop forever if a client only offers versions of TLS that aren't accepted.
class tls_socket_impl : public Poco::Net::StreamSocketImpl {
	Poco::Net::StreamSocket _socket; // The accepted connection, which owns the handle that this object uses too.
	Poco::AutoPtr<tls_certificate> _certificate;
	std::unique_ptr<tls_engine> _engine;
	std::mutex _receive_mutex, _send_mutex, _engine_mutex; // Locked in this order. One thread can receive while another sends.
	std::string _received, _output; // Decrypted data for the script and encrypted data for the network.
	std::atomic<bool> _ready{false}, _failed{false};
	bool _ended = false, _shutdown_sent = false;
	bool fill(bool wait);
	void advance();
	void flush(bool wait);
	void pump();
	void check() const;
	void send_shutdown();
protected:
	~tls_socket_impl() override;
public:
	tls_socket_impl(const Poco::Net::StreamSocket& socket, tls_certificate* certificate);
	bool handshake_step(); // Does what is possible without waiting and returns true once the handshake is complete.
	void handshake(const Poco::Timespan& timeout, const std::function<bool()>& running);
	void abort() { SocketImpl::shutdown(); } // Unlike shutdown(), this can be called while another thread is sending.
	int sendBytes(const void* buffer, int length, int flags = 0) override;
	int receiveBytes(void* buffer, int length, int flags = 0) override;
	int receiveBytes(Poco::Buffer<char>& buffer, int flags = 0, const Poco::Timespan& timeout = 100000) override;
	int sendBytes(const Poco::Net::SocketBufVec& buffers, int flags = 0) override;
	int receiveBytes(Poco::Net::SocketBufVec& buffers, int flags = 0) override;
	void sendUrgent(unsigned char data) override;
	std::streamsize sendFile(Poco::FileInputStream& file, std::streamoff offset = 0, std::streamsize count = 0) override;
	int available() override;
	bool poll(const Poco::Timespan& timeout, int mode) override;
	int shutdownSend() override;
	int shutdown() override;
	void close() override;
	bool secure() const override { return true; }
};
// Wraps a connection that was just accepted. The handshake is still to be done.
class tls_socket : public Poco::Net::StreamSocket {
public:
	tls_socket(const Poco::Net::StreamSocket& socket, tls_certificate* certificate) : StreamSocket(new tls_socket_impl(socket, certificate)) {}
};
const int TLS_HANDSHAKE_TIMEOUT = 10000000; // Microseconds.

// The listening socket behind server_socket. If it has a certificate, handshakes are done while the script asks for connections, any number at once, and it only sees those that are ready.
class tls_server_socket_impl : public Poco::Net::ServerSocketImpl {
	static const int MAX_PENDING = 64; // Further clients wait in the system's queue.
	class accepted_socket : public Poco::Net::StreamSocket {
	public:
		accepted_socket(SocketImpl* impl) : StreamSocket(impl) {}
	};
	struct pending {
		Poco::Net::StreamSocket socket;
		Poco::Timestamp start;
	};
	mutable std::mutex _accept_mutex, _certificate_mutex;
	Poco::AutoPtr<tls_certificate> _certificate;
	std::list<pending> _pending;
	std::deque<Poco::Net::StreamSocket> _finished;
	void accept_new();
	void advance();
	bool wait(const Poco::Timespan& timeout);
public:
	void set_certificate(tls_certificate* certificate);
	tls_certificate* get_certificate() const;
	bool accept(const Poco::Timespan& timeout, Poco::Net::StreamSocket& socket);
	bool poll(const Poco::Timespan& timeout, int mode) override;
	void close() override;
};

// Whether a certificate that the system rejects was made trusted by the script. The sender is that of the event.
bool tls_is_trusted_by_script(const void* sender, const Poco::Net::VerificationErrorArgs& args);
void RegisterTLS(asIScriptEngine* engine);
