/* sound_service.cpp - sound service implementation code written by Caturria
 * This is responsible for providing miniaudio with data to play from various sources, from an encrypted pack file to a custom stream from the internet.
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

#include "sound_service.h"
#include <Poco/URI.h>
#include <Poco/URIStreamOpener.h>
#include <Poco/Timespan.h>
#include <Poco/Net/HTTPClientSession.h>
#include <Poco/Net/HTTPCredentials.h>
#include <Poco/Net/HTTPMessage.h>
#include <Poco/Net/HTTPRequest.h>
#include <Poco/Net/HTTPResponse.h>
#include <Poco/Net/HTTPSClientSession.h>
#include <Poco/Net/StreamSocket.h>
#include <Poco/Net/SocketImpl.h>
#include <atomic>
#include <vector>
#include <cassert>
#include <miniaudio.h>
#include "crypto.h"
#include "datastreams.h" // sdl_file_stream, prebuffer_istream
#include "misc_functions.h" // is_valid_utf8
#include "pack.h"
#include "version.h"
#include <Poco/StringTokenizer.h>
#include <Poco/NumberFormatter.h>
#include <Poco/MemoryStream.h>
#include <Poco/NumberParser.h>
#include <sstream>
#include <iostream>
#include <unordered_map>
#include <mutex>

/**
 * The VFS is the glue between the sound service and MiniAudio.
 * We have an opaque structure -- in this case a pointer to the sound_service implementation -- and a series of callbacks which provide MiniAudio an interface to it.
 */
struct sound_service_vfs {
	ma_vfs_callbacks callbacks;
	sound_service *service;
};
#define vfs_cast(x) \
	sound_service_vfs *vfs = static_cast<sound_service_vfs *>(x); \
	if (vfs == NULL) \
	{ \
		return MA_ERROR; \
	}
#define file_cast(x) \
	std::istream *stream = static_cast<std::istream *>(x); \
	if (stream == NULL) \
	{ \
		return MA_ERROR; \
	}

class sound_service_impl : public sound_service {
	/**
	 * Default protocol which loads files directly from the file system.
	 */
	class fs_protocol : public sound_service::protocol {
		static const fs_protocol instance;

	public:
		static const protocol *get_instance() {
			return &instance;
		}
		virtual std::istream *open_uri(const char *uri, const directive_t directive) const {
			sdl_file_input_stream* stream;
			try {
				stream = new sdl_file_input_stream(uri);
				return stream;
			} catch (std::exception &e) {
				set_last_error(e, uri);
				return NULL;
			}
		}
		virtual const std::string get_suffix(const directive_t &directive) const {
			return "fs";
		}
	};
	/**
	 * Default filter which performs no filtering at all and just passes its input through untouched.
	 */
	class null_filter : public filter {
		static const null_filter instance;

	public:
		static const filter *get_instance() {
			return &instance;
		}
		virtual std::istream *wrap(std::istream &source, const directive_t directive) const {
			return &source;
		}
	};

	// A template for registering protocols and filters with the sound service, along with directives and other metadata.
	template <class t>
	class service_registration {
		const t *item;
		directive_t directive; // Arbitrary data that will be sent to the filter or protocol (such as a decryption key), always use atomic operations to access.
		size_t slot;

	public:
		service_registration(const t *item, size_t slot)
			: directive() {
			this->item = item;
			this->slot = slot;
		}
		inline const t *get() const {
			return item;
		}
		inline const directive_t get_directive() const {
			return std::atomic_load_explicit(&directive, std::memory_order_acquire);
		}
		inline void set_directive(const directive_t &directive) {
			std::atomic_store_explicit(&this->directive, directive, std::memory_order_release);
		}
		inline const size_t get_slot() const {
			return slot;
		}
	};
	typedef service_registration<protocol> protocol_reg_t;
	typedef std::shared_ptr<protocol_reg_t> protocol_registration;
	typedef service_registration<filter> filter_reg_t;
	typedef std::shared_ptr<filter_reg_t> filter_registration;
	std::vector<protocol_registration> protocols;
	protocol_registration default_protocol; // Always access with atomic operations!
	typedef std::vector<filter_registration> filter_array;
	filter_array filters;
	filter_registration default_filter; // Always access with atomic operations!
	sound_service_vfs vfs;
	typedef std::unordered_multimap<std::string, vfs_args> temp_args_t; // Several threads may open the same thing at once, and each removes its own entry when done.
	temp_args_t temp_args;
	std::mutex temp_args_mtx;
	void set_temp_args(const std::string &triplet, const vfs_args &args) {
		std::unique_lock<std::mutex> lock(temp_args_mtx);
		temp_args.emplace(triplet, args);
	}
	bool get_temp_args(const std::string &triplet, vfs_args &dest) {
		std::unique_lock<std::mutex> lock(temp_args_mtx);
		temp_args_t::iterator i = temp_args.find(triplet);
		if (i == temp_args.end())
			return false;
		dest = i->second;
		return true;
	}
public:
	sound_service_impl()
		: protocols(),
		  filters() {
		// Protocol slot zero means use default, so insert a fake/ null registration there to force real slots to start at one.
		protocols.push_back(nullptr);
		size_t slot = 0;
		register_protocol(fs_protocol::get_instance(), slot);
		set_default_protocol(slot);
		assert(slot == fs_protocol_slot);
		// Filters also have a special null slot at zero:
		filters.push_back(nullptr);
		register_filter(null_filter::get_instance(), slot);
		set_default_filter(slot);
		assert(slot == null_filter_slot);
		// Assemble the VFS, which gets passed to MiniAudio so that it can interface with this.
		vfs.service = this;
		vfs.callbacks.onClose = onClose;
		vfs.callbacks.onInfo = onInfo;
		vfs.callbacks.onOpen = onOpen;
		vfs.callbacks.onOpenW = NULL; // Todo: do we need this?
		vfs.callbacks.onRead = onRead;
		vfs.callbacks.onSeek = onSeek;
		vfs.callbacks.onTell = onTell;
		vfs.callbacks.onWrite = NULL;
	}
	virtual ~sound_service_impl() {
	}
	bool register_protocol(const sound_service::protocol *proto, size_t &slot) {
		try {
			protocols.push_back(std::make_shared<protocol_reg_t>(proto, protocols.size()));
			slot = protocols.size() - 1;
			return true;
		} catch (std::exception e) {
			return false;
		}
	}
	bool register_filter(const sound_service::filter *the_filter, size_t &slot) {
		try {
			filters.push_back(std::make_shared<filter_reg_t>(the_filter, filters.size()));
			slot = filters.size() - 1;
			return true;
		} catch (std::exception &) {
			return false;
		}
	}

	bool set_default_protocol(size_t slot) {
		if (slot >= protocols.size())
			return false;
		std::atomic_store(&default_protocol, protocols[slot]);
		return true;
	}
	const protocol *get_protocol(size_t slot) {
		if (slot < 0 || slot >= protocols.size())
			return nullptr;
		return protocols[slot]->get();
	}
	const protocol *get_default_protocol() {
		return std::atomic_load(&default_protocol)->get();
	}
	bool is_default_protocol(size_t slot) {
		if (slot < 0 || slot >= protocols.size())
			return false;
		return protocols[slot] == std::atomic_load(&default_protocol);
	}
	bool set_default_filter(size_t slot) {
		if (slot < 0 || slot >= filters.size())
			return false;
		std::atomic_store(&default_filter, filters[slot]);
		return true;
	}
	bool is_default_filter(size_t slot) {
		if (slot < 0 || slot >= filters.size())
			return false;
		return filters[slot] == std::atomic_load(&default_filter);
	}
	bool set_protocol_directive(size_t slot, const directive_t &new_directive) {
		if (slot < 0 || slot >= protocols.size())
			return false;
		protocols[slot]->set_directive(new_directive);
		return true;
	}
	const directive_t get_protocol_directive(size_t slot) const {
		if (slot < 0 || slot >= protocols.size())
			return nullptr;
		return protocols[slot]->get_directive();
	}
	bool set_filter_directive(size_t slot, const directive_t &new_directive) {
		if (slot < 0 || slot >= filters.size())
			return false;
		filters[slot]->set_directive(new_directive);
		return true;
	}
	std::string prepare_triplet(const std::string &name, const size_t protocol_slot, const directive_t protocol_directive, const size_t filter_slot, directive_t filter_directive) {
		if (protocol_slot >= protocols.size())
			return "";
		if (!is_valid_utf8(name))
			return "";
		vfs_args args;
		protocol_registration preg;
		// Slot zero means use default:
		preg = (protocol_slot == 0 ? std::atomic_load(&default_protocol) : protocols[protocol_slot]);
		args.name = name;
		args.protocol_slot = preg->get_slot();
		args.protocol_directive = protocol_directive == nullptr ? preg->get_directive() : protocol_directive;
		// Filter selection.
		filter_registration freg;
		// Filter slot zero means use default:
		freg = (filter_slot == 0 ? std::atomic_load(&default_filter) : filters[filter_slot]);
		args.filter_slot = freg->get_slot();
		args.filter_directive = (filter_directive == nullptr ? freg->get_directive() : filter_directive);
		// Build our triplet. This is the name that will actually be remembered by MiniAudio's resource manager.
		std::stringstream triplet;
		triplet << name
		        << "\x1e"
		        << args.protocol_slot
		        << "\x1e"
		        << preg->get()->get_suffix(args.protocol_directive);
		set_temp_args(triplet.str(), args);

		return triplet.str();
	}
	std::istream *open_triplet(const char *triplet, size_t filter_slot = 0, const directive_t filter_directive = nullptr) {
		// Get our VFS args back.
		vfs_args args;
		if (!get_temp_args(triplet, args))
			return nullptr;
		const protocol *proto = protocols[args.protocol_slot]->get();
		const unsigned int errors = last_error_count();
		std::istream *result = proto->open_uri(args.name.c_str(), args.protocol_directive);

		if (result)
			return apply_filter(result, args.filter_slot, args.filter_directive);
		if (last_error_count() == errors) set_last_error(LAST_ERROR_UNKNOWN, args.name + ": the sound can't be opened"); // Such as a pack from a plugin.
		std::unique_lock<std::mutex> lock(temp_args_mtx);
		temp_args_t::iterator i = temp_args.find(triplet);
		if (i != temp_args.end()) i->second.error = peek_last_error();
		return nullptr;
	}
	bool cleanup_triplet(const std::string &triplet) {
		std::unique_lock<std::mutex> lock(temp_args_mtx);
		temp_args_t::iterator i = temp_args.find(triplet);
		if (i == temp_args.end())
			return false;
		temp_args.erase(i);
		return true;
	}
	bool get_open_error(const std::string &triplet, last_error &error) {
		vfs_args args;
		if (!get_temp_args(triplet, args) || args.error.code == LAST_ERROR_NONE)
			return false;
		error = args.error;
		return true;
	}
	std::istream *apply_filter(std::istream *source, size_t filter_slot = 0, const directive_t filter_directive = nullptr) {
		if (source == NULL)
			return NULL;
		const filter *f = filters[filter_slot]->get();
		std::istream *filtered = f->wrap(*source, filter_directive);
		// For now just return the raw source if the filter rejects it.
		// Todo: decide how we want to handle filter rejection. Should it pass through? reject the source outright? Make this configurable globally at the sound service level? Or let filters handle it case by case via directive?
		if (filtered == nullptr) {
			source->seekg(0);
			return source;
		}
		return filtered;
	}

	sound_service_vfs *get_vfs() {
		return &vfs;
	}

private:
	// Callbacks that glue MiniAudio to the sound service.

	static ma_result onOpen(ma_vfs *pVFS, const char *pFilePath, ma_uint32 openMode, ma_vfs_file *pFile) {
		vfs_cast(pVFS);
		std::istream *file = vfs->service->open_triplet(pFilePath);
		if (file == NULL) {
			return MA_ERROR; // Not found, not permitted, etc.
		}
		*pFile = file;

		return MA_SUCCESS;
	}
	static ma_result onClose(ma_vfs *pVFS, ma_vfs_file file) {

		file_cast(file);
		delete stream;

		return MA_SUCCESS;
	}
	static ma_result onRead(ma_vfs *pVFS, ma_vfs_file file, void *pDst, size_t sizeInBytes, size_t *pBytesRead) {
		if (pBytesRead) *pBytesRead = 0;
		file_cast(file);
		// Only a real end of stream stops a read; a failbit left behind by a refused seek (a live stream refuses seeks it can't satisfy) must not be mistaken for one.
		if (stream->eof()) return MA_AT_END;
		if (!stream->good()) stream->clear();
		stream->read((char *)pDst, sizeInBytes);
		if (pBytesRead) *pBytesRead = stream->gcount();
		return stream->gcount() > 0? MA_SUCCESS : MA_AT_END;
	}
	static ma_result onSeek(ma_vfs *pVFS, ma_vfs_file file, ma_int64 offset, ma_seek_origin origin) {
		file_cast(file);
		stream->clear();
		std::ios_base::seekdir dir;
		switch (origin) {
			case ma_seek_origin_start:
				dir = stream->beg;
				break;
			case ma_seek_origin_current:
				dir = stream->cur;
				break;
			case ma_seek_origin_end:
				dir = stream->end;
				break;
			default: // Should never get here.
				return MA_ERROR;
		}
		stream->seekg(offset, dir);
		if (stream->fail()) {
			stream->clear(); // the reads that follow still need this stream, so leave it usable
			return MA_NOT_IMPLEMENTED;
		}
		return MA_SUCCESS;
	}
	static ma_result onTell(ma_vfs *pVFS, ma_vfs_file file, ma_int64 *pCursor) {
		file_cast(file);
		stream->clear(); // tellg refuses to answer on a failed stream, and the failure may not be its own
		ma_int64 result = stream->tellg();
		*pCursor = result != -1? result : 0;
		if (result == -1) {
			stream->clear();
			return MA_NOT_IMPLEMENTED;
		}
		return MA_SUCCESS;
	}
	static ma_result onInfo(ma_vfs *pVFS, ma_vfs_file file, ma_file_info *pInfo) {
		file_cast(file);
		stream->clear();
		size_t cursor = stream->tellg();
		stream->seekg(0, stream->end);
		if (stream->fail()) {
			pInfo->sizeInBytes = 0;
			stream->clear();
			return MA_NOT_IMPLEMENTED;
		}
		pInfo->sizeInBytes = stream->tellg();
		stream->seekg(cursor, stream->beg);
		return MA_SUCCESS;
	}
};

std::unique_ptr<sound_service> sound_service::make() {
	try {
		return std::make_unique<sound_service_impl>();
	} catch (std::exception &) {
		throw std::runtime_error("Unable to create the sound service.");
	}
}
sound_service::sound_service() {
}
sound_service::~sound_service() {
}
const sound_service_impl::fs_protocol sound_service_impl::fs_protocol::instance;
const sound_service_impl::null_filter sound_service_impl::null_filter::instance;

// ChaCha encryption sound service filter
const sound_service::filter *encryption_filter::get_instance() {
	return &instance;
}
encryption_filter::encryption_filter() {
}
std::istream *encryption_filter::wrap(std::istream &source, const directive_t directive) const {
	// Key is expected to have been passed in through the directive interface.
	const std::shared_ptr<const std::string> key = std::static_pointer_cast<const std::string>(directive);
	if (key == nullptr)
		return &source;
	try {
		return &(new chacha_istream(source, *key))->own_source(true);
	} catch (std::exception &) {
		// Not encrypted or not valid.
		return nullptr;
	}
}
encryption_filter encryption_filter::instance;

// Memory buffer sound service protocol implementation
static std::atomic<uint64_t> g_next_memory_id = 0;
struct memory_args {
	const void *data;
	size_t size;
	uint64_t id; // Prevents caching by resource manager.
};

std::istream *memory_protocol::open_uri(const char *uri, const directive_t directive) const {
	// This proto doesn't care about the URI itself.
	std::shared_ptr<const memory_args> args = std::static_pointer_cast<const memory_args>(directive);
	if (args == nullptr)
		return nullptr;
	return new Poco::MemoryInputStream((const char *)args->data, args->size);
}
const std::string memory_protocol::get_suffix(const directive_t &directive) const {
	std::shared_ptr<const memory_args> args = std::static_pointer_cast<const memory_args>(directive);
	return Poco::NumberFormatter::format(args->id);
}
directive_t memory_protocol::directive(const void *data, size_t size) {
	std::shared_ptr<memory_args> args = std::make_shared<memory_args>();
	args->data = data;
	args->size = size;
	args->id = g_next_memory_id++;
	return args;
}
const memory_protocol memory_protocol::instance;
const sound_service::protocol *memory_protocol::get_instance() {
	return &instance;
}

// pack file sound service protocol
std::istream *pack_protocol::open_uri(const char *uri, const directive_t directive) const {
	std::shared_ptr<const pack_interface> obj = std::static_pointer_cast<const pack_interface>(directive);
	if (obj == nullptr)
		return nullptr;
	std::istream *item = obj->get_file(uri);
	return item;
}
const std::string pack_protocol::get_suffix(const directive_t &directive) const {
	std::shared_ptr<const pack_interface> obj = std::static_pointer_cast<const pack_interface>(directive);
	if (obj == nullptr)
		return "error";
	return obj->get_pack_name();
}
const pack_protocol pack_protocol::instance;
const sound_service::protocol *pack_protocol::get_instance() {
	return &instance;
}

// internet stream sound service protocol, combining bounded HTTP/HTTPS client sessions (or Poco::URIStreamOpener for other schemes) with our prebuffer_istream.
static std::atomic<unsigned int> g_sound_netstream_timeout{10000};
unsigned int get_sound_netstream_timeout() { return g_sound_netstream_timeout.load(std::memory_order_relaxed); }
void set_sound_netstream_timeout(unsigned int timeout_ms) { g_sound_netstream_timeout.store(timeout_ms, std::memory_order_relaxed); }

namespace {
class http_session_streambuf : public std::streambuf {
	std::unique_ptr<Poco::Net::HTTPClientSession> _session;
	std::istream& _istr;
	std::atomic<bool> _failed{false};
	char _ch = 0;
public:
	http_session_streambuf(std::istream& istr, std::unique_ptr<Poco::Net::HTTPClientSession> session)
		: _session(std::move(session)), _istr(istr) {}
	// Wakes a thread that is blocked reading from the socket. HTTPSession::abort would also close it and, for HTTPS, free the TLS state that the other thread is still using, so only stop the traffic here and leave the rest to the destructor.
	void abort() {
		_failed.store(true, std::memory_order_release);
		if (!_session) return;
		Poco::Net::SocketImpl* socket = _session->socket().impl();
		try {
			socket->Poco::Net::SocketImpl::shutdownReceive(); // Not the TLS override, for the same reason.
		} catch (const std::exception&) {
		}
		#ifdef _WIN32
		CancelIoEx(reinterpret_cast<HANDLE>(socket->sockfd()), nullptr); // On Windows, shutting a socket down only affects later reads and not one that is already waiting.
		#endif
	}
protected:
	std::streamsize xsgetn(char* s, std::streamsize n) override {
		if (_failed.load(std::memory_order_acquire) || n <= 0) return 0;
		std::streamsize total = 0;
		if (gptr() < egptr()) {
			*s++ = *gptr();
			gbump(1);
			n--;
			total++;
		}
		if (n > 0) {
			try {
				_istr.read(s, n);
				std::streamsize got = _istr.gcount();
				total += got;
				if (got == 0 || _istr.bad()) _failed.store(true, std::memory_order_release);
			} catch (const std::exception&) {
				_failed.store(true, std::memory_order_release);
			}
		}
		return total;
	}
	int_type underflow() override {
		if (gptr() < egptr()) return traits_type::to_int_type(*gptr());
		if (_failed.load(std::memory_order_acquire)) return traits_type::eof();
		try {
			_istr.read(&_ch, 1);
			if (_istr.gcount() == 1) {
				setg(&_ch, &_ch, &_ch + 1);
				return traits_type::to_int_type(_ch);
			}
		} catch (const std::exception&) {
		}
		_failed.store(true, std::memory_order_release);
		return traits_type::eof();
	}
};

class http_session_ios : public virtual std::ios {
protected:
	http_session_streambuf _buf;
public:
	http_session_ios(std::istream& istr, std::unique_ptr<Poco::Net::HTTPClientSession> session)
		: _buf(istr, std::move(session)) {
		init(&_buf);
	}
	void abort() { _buf.abort(); }
};

class http_session_istream : public http_session_ios, public std::istream {
public:
	http_session_istream(std::istream& istr, std::unique_ptr<Poco::Net::HTTPClientSession> session)
		: http_session_ios(istr, std::move(session)), std::istream(&_buf) {}
};

std::istream* open_http_netstream(Poco::URI uri, unsigned int timeout_ms, bool& length_known) {
	static constexpr int MAX_REDIRECTS = 10;
	Poco::Net::HTTPCredentials creds;
	Poco::Net::HTTPResponse auth_response;
	bool authorized = false;
	for (int redirects = 0; redirects <= MAX_REDIRECTS; redirects++) {
		const std::string& scheme = uri.getScheme();
		if (scheme != "http" && scheme != "https") return nullptr;
		if (!uri.getUserInfo().empty() && creds.empty()) creds.fromURI(uri);
		std::unique_ptr<Poco::Net::HTTPClientSession> session = (scheme == "https")
			? std::make_unique<Poco::Net::HTTPSClientSession>(uri.getHost(), uri.getPort())
			: std::make_unique<Poco::Net::HTTPClientSession>(uri.getHost(), uri.getPort());
		session->setKeepAlive(false);
		if (timeout_ms > 0) {
			Poco::Timespan ts(static_cast<Poco::Timespan::TimeDiff>(timeout_ms) * 1000);
			session->setTimeout(ts, ts, ts);
		}
		std::string path = uri.getPathAndQuery();
		if (path.empty()) path = "/";
		Poco::Net::HTTPRequest req(Poco::Net::HTTPRequest::HTTP_GET, path, Poco::Net::HTTPMessage::HTTP_1_1);
		req.set("User-Agent", "nvgt " + NVGT_VERSION);
		if (authorized && !creds.empty()) creds.authenticate(req, auth_response);
		session->sendRequest(req);
		Poco::Net::HTTPResponse response;
		std::istream& rs = session->receiveResponse(response);
		auto status = response.getStatus();
		if (status == Poco::Net::HTTPResponse::HTTP_MOVED_PERMANENTLY ||
			status == Poco::Net::HTTPResponse::HTTP_FOUND ||
			status == Poco::Net::HTTPResponse::HTTP_SEE_OTHER ||
			status == Poco::Net::HTTPResponse::HTTP_TEMPORARY_REDIRECT ||
			status == Poco::Net::HTTPResponse::HTTP_PERMANENT_REDIRECT) {
			if (!response.has("Location")) return nullptr;
			uri.resolve(response.get("Location"));
			authorized = false;
			creds.clear();
			continue;
		}
		if (status == Poco::Net::HTTPResponse::HTTP_UNAUTHORIZED && !authorized && !creds.empty()) {
			auth_response = response;
			authorized = true;
			continue;
		}
		if (status < 200 || status >= 300) {
			const int code = status == 404 || status == 410 ? LAST_ERROR_NOT_FOUND : status == 401 || status == 403 ? LAST_ERROR_ACCESS_DENIED : LAST_ERROR_NETWORK;
			throw error_code_exception(code, "the server answered with status " + std::to_string(int(status)) + " " + response.getReason());
		}
		length_known = response.getContentLength64() != Poco::Net::HTTPMessage::UNKNOWN_CONTENT_LENGTH;
		return new http_session_istream(rs, std::move(session));
	}
	throw error_code_exception(LAST_ERROR_NETWORK, "the server redirects too often");
}

// Connects to a URI. cancel receives a function that wakes a thread blocked reading from the stream if that is possible, and finite whether the stream is known to end, unlike a radio station.
std::istream* open_netstream(const std::string& uri, std::function<void()>& cancel, bool& finite) {
	Poco::URI parsed_uri(uri);
	const std::string& scheme = parsed_uri.getScheme();
	finite = true;
	if (scheme != "http" && scheme != "https") return Poco::URIStreamOpener::defaultOpener().open(uri);
	std::istream* stream = open_http_netstream(parsed_uri, g_sound_netstream_timeout.load(std::memory_order_relaxed), finite);
	if (auto* http_stream = dynamic_cast<http_session_istream*>(stream)) cancel = [http_stream]() { http_stream->abort(); };
	return stream;
}
} // namespace

std::istream *netstream_protocol::open_uri(const char *uri, const directive_t directive) const {
	try {
		std::function<void()> cancel;
		bool finite = false;
		std::unique_ptr<std::istream> owned(open_netstream(uri, cancel, finite));
		if (!owned) return nullptr;
		auto *prebuf = new prebuffer_istream(*owned);
		prebuf->own_source(true);
		if (cancel) prebuf->set_cancel_callback(cancel);
		if (finite) prebuf->set_reopen_callback([address = std::string(uri)](std::function<void()>& cancel) { // So that files larger than the window can loop.
			bool finite;
			return open_netstream(address, cancel, finite);
		});
		owned.release();
		return prebuf;
	} catch(std::exception& e) { set_last_error(e, uri); }
	return nullptr;
}
const std::string netstream_protocol::get_suffix(const directive_t &directive) const { return "URI"; }
const netstream_protocol netstream_protocol::instance;
const sound_service::protocol *netstream_protocol::get_instance() { return &instance; }
