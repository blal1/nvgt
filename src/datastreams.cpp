/* datastreams.cpp - iostreams wrapper implementation code
 * When I started learning c++ I was quite confused by std streams and considered them to be bulky and generally useless. However an extended period of considering how much I should use the poco c++ libraries caused me to look at their headers so much that I finally learned how useful these things can be especially with the collection of streams provided by Poco, and thus this is an attempt to wrap them.
 * If a hex file is stored on the internet compressed, we will be able to:
 * hex_decoder stream(deflating_reader(internet_session.get("https://path.to/file"))); string first4 = stream.read(4);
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

#include <exception>
#include <Poco/AutoPtr.h>
#include <Poco/Base32Decoder.h>
#include <Poco/Base32Encoder.h>
#include <Poco/Base64Decoder.h>
#include <Poco/Base64Encoder.h>
#include <Poco/BinaryReader.h>
#include <Poco/BinaryWriter.h>
#include <Poco/CountingStream.h>
#include <Poco/DeflatingStream.h>
#include <Poco/Exception.h>
#include <Poco/FileStream.h>
#include <mutex>
#include <unordered_set>
#include <Poco/Format.h>
#include <Poco/HexBinaryDecoder.h>
#include <Poco/HexBinaryEncoder.h>
#include <Poco/InflatingStream.h>
#include <Poco/LineEndingConverter.h>
#include <Poco/MemoryStream.h>
#include <Poco/NullStream.h>
#include <Poco/RandomStream.h>
#include <Poco/RefCountedObject.h>
#include <Poco/StreamCopier.h>
#include <Poco/String.h>
#include <Poco/TeeStream.h>
#include <Poco/TextEncoding.h>
#include <climits>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include "datastreams.h"
#include "asset_files.h"
#include "last_error.h"
#include "nvgt.h"          // subsystems.
#include "crypto.h" //Custom asset encryption stream.

using namespace Poco;

// SDL file stream implementation
sdl_file_stream_buf::sdl_file_stream_buf() : BufferedBidirectionalStreamBuf(8192, std::ios::in | std::ios::out), _handle(nullptr), _owns_handle(true) {}
sdl_file_stream_buf::~sdl_file_stream_buf() { close(); }
void sdl_file_stream_buf::open(const std::string& path, const std::string& mode) {
	close();
	resetBuffers();
	_owns_handle = true;
	_path = path;
	clear_system_error();
	_handle = open_file(path, mode);
	if (!_handle) throw FileException("Cannot open file: " + path, get_sdl_system_error());
	// Parse the mode string just to the extent that we can disable read or write features on the bidirectional buffer depending on stream type.
	std::ios::openmode new_mode{};
	for (char c : mode) {
		if (c == 'r') new_mode |= std::ios::in;
		else if (c == 'w') new_mode |= std::ios::out;
		else if (c == 'a') new_mode |= std::ios::out | std::ios::app;
		else if (c == '+') new_mode |= std::ios::in | std::ios::out | std::ios::app;
	}
	setMode(new_mode);
}
void sdl_file_stream_buf::attach(SDL_IOStream* io, std::ios::openmode mode) {
	close();
	resetBuffers();
	_handle = io;
	_owns_handle = false;
	setMode(mode);
}
void sdl_file_stream_buf::detach() {
	if (_handle) {
		if (getMode() & std::ios::out) sync();
		_handle = nullptr;
	}
}
bool sdl_file_stream_buf::close() {
	bool success = true;
	if (_handle) {
		sync();
		if (_owns_handle) success = SDL_CloseIO(_handle);
		_handle = nullptr;
	}
	_path.clear();
	return success;
}
SDL_IOStream* sdl_file_stream_buf::nativeHandle() const { return _handle; }
uint64_t sdl_file_stream_buf::size() const { return _handle? SDL_GetIOSize(_handle) : 0; }
void sdl_file_stream_buf::flushToDisk() {
	if (!_handle) return;
	if (getMode() & std::ios::out) sync();
	SDL_FlushIO(_handle);
}
std::streamsize sdl_file_stream_buf::readFromDevice(char* buffer, std::streamsize length) {
	if (!_handle) return -1;
	size_t bytes_read = SDL_ReadIO(_handle, buffer, length);
	if (bytes_read > 0) return bytes_read;
	if (SDL_GetIOStatus(_handle) == SDL_IO_STATUS_EOF) return 0;
	if (SDL_GetIOStatus(_handle) == SDL_IO_STATUS_ERROR) set_last_sdl_error("", LAST_ERROR_READ);
	return -1;
}
std::streamsize sdl_file_stream_buf::writeToDevice(const char* buffer, std::streamsize length) {
	if (!_handle) return -1;
	size_t bytes_written = SDL_WriteIO(_handle, buffer, length);
	if (bytes_written > 0) return bytes_written;
	if (SDL_GetIOStatus(_handle) != SDL_IO_STATUS_ERROR) return 0;
	set_last_sdl_error("", LAST_ERROR_WRITE);
	return -1;
}
std::streampos sdl_file_stream_buf::seekoff(std::streamoff off, std::ios::seekdir dir, std::ios::openmode mode) {
	if (!_handle) return std::streampos(std::streamoff(-1));
	if (off == 0 && dir == std::ios::cur && !(getMode() & std::ios::out)) { // Only asks for the position. Keep the buffer, because a compressed Android asset can only go back by decompressing it from the beginning.
		const int64_t pos = SDL_TellIO(_handle);
		return pos < 0 ? pos : pos - (egptr() - gptr());
	}
	if (getMode() & std::ios::out) sync();
	if (dir == std::ios::cur && mode & std::ios::in) off -= static_cast<std::streamoff>(egptr() - gptr());
	resetBuffers();
	int64_t new_pos = SDL_SeekIO(_handle, off, seekdir_to_whence(dir));
	if (new_pos < 0) return -1;
	return new_pos;
}
std::streampos sdl_file_stream_buf::seekpos(std::streampos pos, std::ios::openmode mode) {
	if (!_handle) return -1;
	if (getMode() & std::ios::out) sync();
	resetBuffers();
	int64_t new_pos = SDL_SeekIO(_handle, pos, SDL_IO_SEEK_SET);
	if (new_pos < 0) return -1;
	return new_pos;
}
SDL_IOWhence sdl_file_stream_buf::seekdir_to_whence(std::ios::seekdir dir) const {
	switch (dir) {
		case std::ios::beg: return SDL_IO_SEEK_SET;
		case std::ios::end: return SDL_IO_SEEK_END;
		default: return SDL_IO_SEEK_CUR;
	}
}

sdl_file_ios::sdl_file_ios() { poco_ios_init(&_buf); }
void sdl_file_ios::open(const std::string& path, const std::string& mode) { clear(); _buf.open(path, mode); }
void sdl_file_ios::attach(SDL_IOStream* io, std::ios::openmode mode) { clear(); _buf.attach(io, mode); }
void sdl_file_ios::detach() { _buf.detach(); }
void sdl_file_ios::close() { if (!_buf.close()) setstate(std::ios::badbit); }
sdl_file_stream_buf* sdl_file_ios::rdbuf() { return &_buf; }
sdl_file_ios::NativeHandle sdl_file_ios::nativeHandle() const { return _buf.nativeHandle(); }
uint64_t sdl_file_ios::size() const { return _buf.size(); }
void sdl_file_ios::flushToDisk() { _buf.flushToDisk(); }

sdl_file_input_stream::sdl_file_input_stream() : std::istream(&_buf) {}
sdl_file_input_stream::sdl_file_input_stream(const std::string& path, const std::string& mode) : std::istream(&_buf) { open(path, mode); }
sdl_file_input_stream::sdl_file_input_stream(SDL_IOStream* io) : std::istream(&_buf) { attach(io, std::ios::in); }

sdl_file_output_stream::sdl_file_output_stream() : std::ostream(&_buf) {}
sdl_file_output_stream::sdl_file_output_stream(const std::string& path, const std::string& mode) : std::ostream(&_buf) { open(path, mode); }
sdl_file_output_stream::sdl_file_output_stream(SDL_IOStream* io) : std::ostream(&_buf) { attach(io, std::ios::out); }

sdl_file_stream::sdl_file_stream() : std::iostream(&_buf) {}
sdl_file_stream::sdl_file_stream(const std::string& path, const std::string& mode) : std::iostream(&_buf) { open(path, mode); }
sdl_file_stream::sdl_file_stream(SDL_IOStream* io, std::ios::openmode mode) : std::iostream(&_buf) { attach(io, mode); }

// Prebuffered input stream implementation
std::atomic<std::size_t> g_netstream_buffer_size{512 * 1024};
std::atomic<std::size_t> g_netstream_buffered{0};

prebuffer_istreambuf::prebuffer_istreambuf(std::istream& source, std::size_t prebuffer_size) : BasicBufferedStreamBuf(4096, std::ios_base::in), source(&source), detect_window(prebuffer_size > 0 ? prebuffer_size : WINDOW_CAP), window_pos(0), window_closed(false), ring_head(0), ring_tail(0), ring_count(0), stopping(false), restarting(false), source_done(false), owns_source(false) {
	if (!source.good()) throw std::invalid_argument("Source stream is invalid.");
	window.reserve(detect_window); // once, so that appending never reallocates while audio is being served
	std::size_t cap = g_netstream_buffer_size.load(std::memory_order_relaxed);
	if (cap < READ_CHUNK * 2) cap = READ_CHUNK * 2; // a ring smaller than two reads cannot hold anything useful
	ring.resize(cap);
	reader = std::thread(&prebuffer_istreambuf::reader_loop, this);
}
prebuffer_istreambuf::~prebuffer_istreambuf() {
	cancel();
	if (reader.joinable()) reader.join();
	std::size_t remaining = 0;
	{
		std::lock_guard<std::mutex> lock(mtx);
		remaining = ring_count;
	}
	g_netstream_buffered.compare_exchange_strong(remaining, 0, std::memory_order_relaxed);
	if (owns_source) delete source;
}
void prebuffer_istreambuf::cancel() {
	std::lock_guard<std::mutex> cancel_lock(cancel_mtx);
	std::function<void()> cb;
	{
		std::lock_guard<std::mutex> lock(mtx);
		stopping = true;
		cb.swap(cancel_cb);
	}
	drained.notify_all();
	filled.notify_all();
	if (cb) {
		try {
			cb();
		} catch (...) {
		}
	}
}
void prebuffer_istreambuf::own_source(bool owns) { owns_source = owns; }
void prebuffer_istreambuf::set_cancel_callback(std::function<void()> cb) {
	std::lock_guard<std::mutex> lock(mtx);
	cancel_cb = std::move(cb);
}
void prebuffer_istreambuf::set_reopen_callback(std::function<std::istream*(std::function<void()>&)> cb) { reopen_cb = std::move(cb); }
bool prebuffer_istreambuf::restart() {
	if (!reopen_cb || !owns_source) return false;
	{
		std::lock_guard<std::mutex> cancel_lock(cancel_mtx);
		std::function<void()> cb;
		{
			std::lock_guard<std::mutex> lock(mtx);
			if (stopping) return false;
			restarting = true;
			cb.swap(cancel_cb);
		}
		drained.notify_all();
		if (cb) { // The reader thread may be waiting for the network.
			try {
				cb();
			} catch (...) {
			}
		}
	}
	if (reader.joinable()) reader.join();
	delete source;
	source = nullptr;
	std::function<void()> cb;
	try {
		source = reopen_cb(cb);
	} catch (const std::exception&) {
	}
	std::lock_guard<std::mutex> lock(mtx);
	setg(nullptr, nullptr, nullptr);
	window.clear();
	window_pos = 0;
	ring_head = ring_tail = ring_count = 0;
	g_netstream_buffered.store(0, std::memory_order_relaxed);
	restarting = false;
	source_done = source == nullptr;
	window_closed = source_done;
	if (source_done || stopping) return false;
	cancel_cb = std::move(cb);
	window.reserve(detect_window);
	reader = std::thread(&prebuffer_istreambuf::reader_loop, this);
	return true;
}
std::size_t prebuffer_istreambuf::buffered() const {
	std::lock_guard<std::mutex> lock(mtx);
	return ring_count;
}
void prebuffer_istreambuf::reader_loop() {
	std::vector<char> chunk(READ_CHUNK);
	while (true) {
		{
			std::unique_lock<std::mutex> lock(mtx);
			drained.wait(lock, [this] { return stopping || restarting || ring_count + READ_CHUNK <= ring.size(); });
			if (stopping || restarting) return;
		}
		// Read outside the lock so network I/O never stalls the consumer draining the ring.
		std::size_t got = 0;
		try {
			source->read(chunk.data(), static_cast<std::streamsize>(READ_CHUNK));
			got = static_cast<std::size_t>(source->gcount());
		} catch (const std::exception&) {
			got = 0;
		}
		std::lock_guard<std::mutex> lock(mtx);
		if (stopping || restarting) return;
		if (got > 0) {
			std::size_t first = std::min(got, ring.size() - ring_head);
			std::memcpy(ring.data() + ring_head, chunk.data(), first);
			if (got > first) std::memcpy(ring.data(), chunk.data() + first, got - first);
			ring_head = (ring_head + got) % ring.size();
			ring_count += got;
			g_netstream_buffered.store(ring_count, std::memory_order_relaxed);
		}
		if (got == 0) { // EOF or unrecoverable read error; stop waking up to poll the source
			source_done = true;
			filled.notify_all();
			return;
		}
		filled.notify_all();
	}
}
std::size_t prebuffer_istreambuf::take(char* out, std::size_t n) {
	if (n == 0) return 0;
	std::unique_lock<std::mutex> lock(mtx);
	filled.wait(lock, [this] { return ring_count > 0 || source_done || stopping; });
	std::size_t give = std::min(n, ring_count);
	if (give > 0) {
		std::size_t first = std::min(give, ring.size() - ring_tail);
		std::memcpy(out, ring.data() + ring_tail, first);
		if (give > first) std::memcpy(out + first, ring.data(), give - first);
		ring_tail = (ring_tail + give) % ring.size();
		ring_count -= give;
		g_netstream_buffered.store(ring_count, std::memory_order_relaxed);
	}
	lock.unlock();
	drained.notify_all();
	return give;
}
std::streamsize prebuffer_istreambuf::readFromDevice(char* buffer, std::streamsize length) {
	if (length <= 0) return 0;
	std::streamsize bytes_read = 0;
	// Anything still inside the window is replayed from memory rather than pulled again.
	if (window_pos < window.size()) {
		std::size_t to_copy = std::min(static_cast<std::size_t>(length), window.size() - window_pos);
		std::memcpy(buffer, window.data() + window_pos, to_copy);
		window_pos += to_copy;
		buffer += to_copy;
		length -= to_copy;
		bytes_read += static_cast<std::streamsize>(to_copy);
	}
	if (length > 0) {
		std::size_t got = take(buffer, static_cast<std::size_t>(length));
		if (!window_closed && got > 0) {
			// Keeps every byte read so far so the window's end tracks the consumer's real position; once it outgrows detect_window it's freed immediately.
			if (got <= detect_window - window.size()) {
				window.insert(window.end(), buffer, buffer + got);
			} else {
				window.clear();
				window.shrink_to_fit();
				window_closed = true;
			}
		}
		window_pos += got;
		bytes_read += static_cast<std::streamsize>(got);
	}
	return bytes_read;
}
std::streampos prebuffer_istreambuf::seekoff(std::streamoff off, std::ios_base::seekdir dir, std::ios_base::openmode which) {
	// Where the reader actually is: the base class reads ahead of it, so those bytes have to come back off window_pos.
	std::streamoff consumed = static_cast<std::streamoff>(window_pos) - (egptr() - gptr());
	if (dir == std::ios_base::cur && off == 0) return consumed; // tellg() arrives here as this; answering it is what lets ma_vfs's onTell succeed
	if (dir == std::ios_base::end) return -1; // the length is unknown, so this genuinely cannot be answered
	return seekpos(dir == std::ios_base::beg ? off : consumed + off, which);
}
std::streampos prebuffer_istreambuf::seekpos(std::streampos pos, std::ios_base::openmode which) {
	if (!(which & std::ios_base::in)) return -1;
	std::streamoff target_off = pos;
	if (target_off < 0) return -1;
	std::size_t target = static_cast<std::size_t>(target_off);
	if (!window_closed) {
		if (target <= window.size()) {
			window_pos = target;
			setg(nullptr, nullptr, nullptr); // drop what the base class had buffered, so it reads through us again
			return pos;
		}
		if (target <= detect_window) {
			// Forward seek within detect_window: pull ahead from the ring into the window so rewinding stays possible.
			while (window.size() < target) {
				std::size_t old_size = window.size();
				std::size_t want = std::min<std::size_t>(READ_CHUNK, target - old_size);
				window.resize(old_size + want);
				std::size_t got = take(window.data() + old_size, want);
				window.resize(old_size + got);
				if (got == 0) return -1;
			}
			window_pos = target;
			setg(nullptr, nullptr, nullptr);
			return pos;
		}
		// Forward seek past detect_window: close the rewind window and fall through to discard up to target.
		std::size_t reached = window.size();
		window.clear();
		window.shrink_to_fit();
		window_closed = true;
		window_pos = reached;
		setg(nullptr, nullptr, nullptr);
	}
	// Window is closed: rewinding means opening the source again if that is possible, but seeking to or ahead of the reader's current position can still be satisfied by advancing/discarding.
	std::size_t buffered_in_base = static_cast<std::size_t>(egptr() - gptr());
	std::size_t consumed = window_pos - buffered_in_base;
	if (target < consumed) return restart() ? seekpos(pos, which) : std::streampos(-1);
	if (target <= window_pos) {
		if (target > consumed) gbump(static_cast<int>(target - consumed));
		return pos;
	}
	setg(nullptr, nullptr, nullptr);
	char discard[READ_CHUNK];
	while (window_pos < target) {
		std::size_t want = std::min(sizeof(discard), target - window_pos);
		std::size_t got = take(discard, want);
		if (got == 0) return -1;
		window_pos += got;
	}
	return pos;
}
prebuffer_istream::prebuffer_istream(std::istream& source, std::size_t prebuffer_size) : basic_istream(new prebuffer_istreambuf(source, prebuffer_size)) {}
prebuffer_istream::~prebuffer_istream() { delete rdbuf(); }
std::istream& prebuffer_istream::own_source(bool owns) {
	prebuffer_istreambuf* buf = static_cast<prebuffer_istreambuf*>(rdbuf());
	if (buf != nullptr) buf->own_source(owns);
	return *this;
}
std::istream& prebuffer_istream::set_cancel_callback(std::function<void()> cb) {
	prebuffer_istreambuf* buf = static_cast<prebuffer_istreambuf*>(rdbuf());
	if (buf != nullptr) buf->set_cancel_callback(std::move(cb));
	return *this;
}
std::istream& prebuffer_istream::set_reopen_callback(std::function<std::istream*(std::function<void()>&)> cb) {
	prebuffer_istreambuf* buf = static_cast<prebuffer_istreambuf*>(rdbuf());
	if (buf != nullptr) buf->set_reopen_callback(std::move(cb));
	return *this;
}
void prebuffer_istream::cancel() {
	prebuffer_istreambuf* buf = static_cast<prebuffer_istreambuf*>(rdbuf());
	if (buf != nullptr) buf->cancel();
}

// Global datastream singletons for cin, cout and cerr.
datastream* g_ds_cout = nullptr;
datastream* g_ds_cin = nullptr;
datastream* g_ds_cerr = nullptr;

datastream_handles::~datastream_handles() {
	if (!owned) return;
	// Sometimes istr and ostr could be set to the same object when dealing with an iostream, thus insure we don't call delete twice on the same stream. Mainly only allow ostr to be deleted if either istr isn't present or we are not dealing with an iostream.
	bool is_iostr = istr && dynamic_cast<std::iostream*>(istr) != nullptr || ostr && dynamic_cast<std::iostream*>(ostr) != nullptr;
	bool delete_ostr = ostr && (!istr || !is_iostr);
	delete istr;
	if (delete_ostr) delete ostr;
}
bool datastream_handles::uses(const datastream_handles* other) const {
	if (this == other) return true;
	for (const auto& source : sources) if (source->uses(other)) return true;
	return false;
}
bool datastream::connect_output(datastream* other) {
	if (!handles || !other->handles || other->handles->uses(handles.get())) return false;
	handles->sources.push_back(other->handles);
	return true;
}
bool datastream::open(std::istream* istr, std::ostream* ostr, const std::string& encoding, int byteorder, datastream* obj) {
	if (no_close)
		return false; // This stream cannot be reopened.
	for (datastream* parent = obj; parent; parent = parent->ds) {
		if (parent == this) return false;
	}
	if (obj && obj->handles && handles && obj->handles->uses(handles.get())) return false;
	if (!encoding.empty()) TextEncoding::byName(encoding); // Throws if there is no such encoding, which must happen before anything changes.
	if (r || w)
		close();
	if (!istr && !ostr)
		return false;
	if (encoding.empty()) {
		r = istr ? new BinaryReader(*istr, BinaryReader::StreamByteOrder(byteorder)) : nullptr;
		w = ostr ? new BinaryWriter(*ostr, BinaryWriter::StreamByteOrder(byteorder)) : nullptr;
	} else {
		TextEncoding& enc = TextEncoding::byName(encoding);
		r = istr ? new BinaryReader(*istr, enc, BinaryReader::StreamByteOrder(byteorder)) : nullptr;
		w = ostr ? new BinaryWriter(*ostr, enc, BinaryWriter::StreamByteOrder(byteorder)) : nullptr;
	}
	ds = obj;
	_istr = istr;
	_ostr = ostr;
	handles = std::make_shared<datastream_handles>();
	handles->istr = istr;
	handles->ostr = ostr;
	if (obj && obj->handles) handles->sources.push_back(obj->handles);
	return true;
}
// Does something with a stream. Standard streams swallow the exceptions of their buffers and only become bad, so if that happens now, this has the exception thrown again to record it. Nothing else changes for the caller.
template <class F>
static void record_stream_error(std::ios& stream, int code, F&& function) {
	const std::ios::iostate mask = stream.exceptions();
	if (stream.bad() || mask & std::ios::badbit) {
		function();
		return;
	}
	const unsigned int errors = last_error_count();
	stream.exceptions(mask | std::ios::badbit);
	try {
		function();
	} catch (const std::exception& e) {
		stream.exceptions(mask);
		if (!stream.bad()) throw; // Something other than the stream failed.
		if (!dynamic_cast<const std::ios_base::failure*>(&e)) {
			last_error error = describe_exception(e);
			if (error.code == LAST_ERROR_UNKNOWN) error.code = code;
			set_last_error(error);
		} else if (last_error_count() == errors) set_last_error(code, code == LAST_ERROR_READ ? "the stream can't be read" : "the stream can't be written to");
		return;
	} catch (...) {
		stream.exceptions(mask);
		throw;
	}
	stream.exceptions(mask);
}
bool datastream::close(bool close_all) {
	if (no_close || (!r && !w))
		return false; // Nothing opened or stream was marked unclosable, the only fail case.
	if (close_cb) {
		close_cb(this);
		close_cb = nullptr;
	}
	if (r)
		delete r;
	if (w)
		delete w;
	r = nullptr;
	w = nullptr;
	handles->owned = true;
	if (_ostr && (handles.use_count() > 1 || dynamic_cast<FileStream*>(_ostr))) record_stream_error(*_ostr, LAST_ERROR_WRITE, [&] { _ostr->flush(); }); // Another stream may still use this one, so that it only gets deleted along with that. And what is left to write to a file can fail, for example if the disk is full.
	handles.reset();
	_istr = nullptr;
	_ostr = nullptr;
	if (ds) {
		if (close_all)
			ds->close(close_all);
		ds->release();
	}
	ds = nullptr;
	user = nullptr;
	return true;
}
std::ios* datastream::stream() {
	// Returns the opened stream so that we can get relatively easy access to it's functionality that goes beyond read/write. We can return one value here because even though we have both istr and ostr pointers, either they will be equal, or one will be null and if not this class is being used in an undefined circumstance.
	if (_istr)
		return _istr;
	else
		return _ostr;
}
void datastream::clear_before_seek() { // Reaching the end of a stream or failing to seek must not prevent it from being used again after moving elsewhere.
	if (_istr && !_istr->bad()) _istr->clear();
	if (_ostr && !_ostr->bad()) _ostr->clear();
}
bool datastream::seek(uint64_t offset) {
	if (!r && !w)
		return false;
	clear_before_seek();
	if (_istr) {
		_istr->seekg(offset, std::ios::beg);
	}
	if (_ostr)
		_ostr->seekp(offset, std::ios::beg);
	return r && r->good() || w && w->good();
}
bool datastream::seek_end(uint64_t offset) {
	if (!r && !w)
		return false;
	clear_before_seek();
	if (_istr) {
		_istr->seekg(offset, std::ios::end);
	}
	if (_ostr)
		_ostr->seekp(offset, std::ios::end);
	return r && r->good() || w && w->good();
}
bool datastream::seek_relative(int64_t offset) {
	if (!r && !w)
		return false;
	clear_before_seek();
	if (_istr) {
		_istr->seekg(offset, std::ios::cur);
	}
	if (_ostr)
		_ostr->seekp(offset, std::ios::cur);
	return r && r->good() || w && w->good();
}
bool datastream::rseek(uint64_t offset) {
	clear_before_seek();
	if (_istr) {
		_istr->seekg(offset, std::ios::beg);
	}
	return _istr ? _istr->good() : false;
}
bool datastream::rseek_end(uint64_t offset) {
	clear_before_seek();
	if (_istr) {
		_istr->seekg(offset, std::ios::end);
	}
	return _istr ? _istr->good() : false;
}
bool datastream::rseek_relative(int64_t offset) {
	clear_before_seek();
	if (_istr) {
		_istr->seekg(offset, std::ios::cur);
	}
	return _istr ? _istr->good() : false;
}
bool datastream::wseek(uint64_t offset) {
	clear_before_seek();
	if (_ostr)
		_ostr->seekp(offset, std::ios::beg);
	return _ostr ? _ostr->good() : false;
}
bool datastream::wseek_end(uint64_t offset) {
	clear_before_seek();
	if (_ostr)
		_ostr->seekp(offset, std::ios::end);
	return _ostr ? _ostr->good() : false;
}
bool datastream::wseek_relative(int64_t offset) {
	clear_before_seek();
	if (_ostr)
		_ostr->seekp(offset, std::ios::cur);
	return _ostr ? _ostr->good() : false;
}
int64_t datastream::get_pos() {
	if (_istr)
		return _istr->tellg();
	else if (_ostr)
		return _ostr->tellp();
	else
		return 0;
}
int64_t datastream::get_rpos() {
	return _istr ? (int64_t)_istr->tellg() : -1;
}
int64_t datastream::get_wpos() {
	return _ostr ? (int64_t)_ostr->tellp() : -1;
}
std::string datastream::read(unsigned int size) {
	if (!r) return "";
	if (skip_eof && eof()) stream()->clear();
	std::string output;
	if (!size) {
		std::streampos pos = _istr->tellg();
		if (pos > -1) {
			_istr->seekg(0, std::ios::end);
			std::streamoff remaining = _istr->tellg() - pos;
			_istr->clear(); // In case the stream can only tell its position.
			_istr->seekg(pos, std::ios::beg);
			if (remaining > 0 && remaining <= UINT_MAX) size = remaining;
		}
	}
	try {
		if (size > 0) {
			output.resize(size);
			record_stream_error(*_istr, LAST_ERROR_READ, [&] { r->readRaw(&output[0], size); });
			output.resize(r->stream().gcount());
		} else {
			std::vector<char> buffer(8192);
			do {
				record_stream_error(*_istr, LAST_ERROR_READ, [&] { _istr->read(buffer.data(), buffer.size()); });
				output.append(buffer.data(), _istr->gcount());
			} while (_istr->good());
		}
	} catch (std::exception) {
		return "";
	}
	return output;
}
std::string datastream::read_line() {
	if (!_istr) return "";
	if (skip_eof && eof()) stream()->clear();
	std::string result;
	record_stream_error(*_istr, LAST_ERROR_READ, [&] { std::getline(*_istr, result); });
	return result;
}
uint64_t datastream::read_7bit_encoded() {
	if (!_istr) return 0;
	uint64_t integer;
	record_stream_error(*_istr, LAST_ERROR_READ, [&] { r->read7BitEncoded(integer); });
	return integer;
}
void datastream::read_7bit_encoded(uint64_t& integer) {
	if (_istr)
		record_stream_error(*_istr, LAST_ERROR_READ, [&] { r->read7BitEncoded(integer); });
}
void datastream::write_7bit_encoded(uint64_t integer) {
	if (_ostr)
		record_stream_error(*_ostr, LAST_ERROR_WRITE, [&] { w->write7BitEncoded(integer); });
}
bool datastream::can_write() {
	if (!w)
		return false;
	// if (r && w) _ostr->seekp(_istr->tellg()); // Make sure that read and write pointers are in sync.
	if (r && r->eof())
		_istr->clear(); // Should we seek here or something?
	return true;
}
void datastream::flush() {
	if (!_ostr) return;
	record_stream_error(*_ostr, LAST_ERROR_WRITE, [&] { _ostr->flush(); });
	sdl_file_ios* sdlio = dynamic_cast<sdl_file_ios*>(_ostr);
	if (sdlio) sdlio->flushToDisk();
}
unsigned int datastream::write(const std::string& data) {
	if (!can_write())
		return 0;
	std::streamsize pos = _ostr->tellp();
	try {
		record_stream_error(*_ostr, LAST_ERROR_WRITE, [&] { w->writeRaw(data); });
		if (r && w && sync_rw_cursors)
			_istr->seekg(_ostr->tellp()); // Make sure that read and write pointers are in sync.
	} catch (std::exception) {
		return std::streamsize(_ostr->tellp()) - pos;
	}
	if (autoflush) flush();
	return std::streamsize(_ostr->tellp()) - pos; // This is the only function with the extra tellp operations, for bgt backwards compatibility.
}
template <typename T>
datastream& datastream::read(T& value) {
	if (!r) return *this;
	if (skip_eof && eof()) stream()->clear();
	record_stream_error(*_istr, LAST_ERROR_READ, [&] { binary ? (*r) >> value : (*_istr) >> value; });
	return *this;
}
template <typename T>
T datastream::read() {
	T value;
	if constexpr(std::is_same<T, std::string>::value) value = "";
	else value = 0;
	if (!r) return value;
	if (skip_eof && eof()) stream()->clear();
	record_stream_error(*_istr, LAST_ERROR_READ, [&] { binary ? (*r) >> value : (*_istr) >> value; });
	return value;
}
template <typename T>
datastream& datastream::write(T value) {
	if (!can_write())
		return *this;
	record_stream_error(*_ostr, LAST_ERROR_WRITE, [&] { binary ? (*w) << value : (*_ostr) << value; });
	if (autoflush) flush();
	return *this;
}
std::string datastream::read_until(const std::string& text, bool require_full) {
	if (!_istr || text.empty())
		return "";
	if (skip_eof && eof()) stream()->clear();
	std::string result;
	if (!require_full || text.size() == 1) {
		record_stream_error(*_istr, LAST_ERROR_READ, [&] { std::getline(*_istr, result, text[0]); });
		if (_istr->good()) result += text[0];
		return result;
	}
	record_stream_error(*_istr, LAST_ERROR_READ, [&] {
		char c;
		while (_istr->get(c)) {
			result += c;
			if (c == text.back() && endsWith(result, text)) break;
		}
	});
	return result;
}

// This can be used for any datastream that wants to allow a default constructor E. stream is in closed state.
datastream* datastream_empty_factory() {
	return new datastream();
}
// Method that casts anything back to the base datastream class, which in nvgt wraps stringstream.
// This is not a true cast in c++ due to the fact that all datastreams in nvgt use the same c++ class internally. Instead, we add a reference and return the pointer that is passed.
datastream* datastream_cast_to(datastream* ds) {
	if (!ds)
		return nullptr;
	ds->duplicate();
	return ds;
}
// The opposite. Here we attempt casting the pointer returned by ds->stream() to the c++ stream type that is being wrapped and return a pointer if successful/null if not.
template <class T>
datastream* datastream_cast_from(datastream* ds) {
	if (!ds)
		return nullptr;
	if (dynamic_cast<T*>(ds->stream())) {
		ds->duplicate();
		return ds;
	}
	return nullptr;
}
// Opens a stream that was created for the datastream, or deletes it if that fails.
template <class T>
bool open_new_stream(datastream* ds, T* stream, bool read, bool write, const std::string& encoding, int byteorder, datastream* ds_connect = nullptr) {
	std::unique_ptr<T> owner(stream);
	std::istream* istr = nullptr;
	std::ostream* ostr = nullptr;
	if constexpr(std::is_base_of<std::istream, T>::value) if (read) istr = stream;
	if constexpr(std::is_base_of<std::ostream, T>::value) if (write) ostr = stream;
	if (!ds->open(istr, ostr, p_streamargs, ds_connect)) return false;
	owner.release();
	return true;
}
template <class T>
bool open_new_stream(datastream* ds, T* stream, f_streamargs) { return open_new_stream(ds, stream, true, true, p_streamargs); }
// Open and factory functions for datastreams who's internal stream takes no arguments and thus can be opened by default.
template <class T>
bool datastream_simple_open(datastream* ds, f_streamargs) {
	return open_new_stream(ds, new T(), p_streamargs);
}
template <class T>
datastream* datastream_simple_factory(f_streamargs) {
	AutoPtr<datastream> ds(new datastream());
	datastream_simple_open<T>(ds, p_streamargs);
	return ds.duplicate();
}

// This function set registers all generic methods and/or properties of a datastream class, sans all non-default factory/open functions. The template parameter should be the c++ stream type being wrapped, such as stringstream of FileStream.
template <typename T>
void RegisterDatastreamReadwrite(asIScriptEngine* engine, const std::string& classname, const std::string& type_name) {
	engine->RegisterObjectMethod(classname.c_str(), format("%s& opShr(%s&out value)", classname, type_name).c_str(), asMETHODPR(datastream, read<T>, (T&), datastream&), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), format("%s read_%s()", type_name, type_name).c_str(), asMETHODPR(datastream, read<T>, (), T), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), format("%s& opShl(%s value)", classname, type_name).c_str(), asMETHODPR(datastream, write<T>, (T), datastream&), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), format("%s& write_%s(%s value)", classname, type_name, type_name).c_str(), asMETHODPR(datastream, write<T>, (T), datastream&), asCALL_THISCALL);
}
template <class T, datastream_factory_type factory>
void RegisterDatastreamType(asIScriptEngine* engine, const std::string& classname) {
	engine->RegisterObjectType(classname.c_str(), 0, asOBJ_REF);
	if constexpr(factory == datastream_factory_closed)
		engine->RegisterObjectBehaviour(classname.c_str(), asBEHAVE_FACTORY, format("%s@ d()", classname).c_str(), asFUNCTION(datastream_empty_factory), asCALL_CDECL);
	else if constexpr(factory == datastream_factory_opened) {
		engine->RegisterObjectBehaviour(classname.c_str(), asBEHAVE_FACTORY, format("%s@ s(const string&in encoding = \"\", int byteorder = 1)", classname).c_str(), asFUNCTION((datastream_simple_factory<T>)), asCALL_CDECL);
		engine->RegisterObjectMethod(classname.c_str(), "bool open(const string&in encoding = \"\", int byteorder = 1)", asFUNCTION((datastream_simple_open<T>)), asCALL_CDECL_OBJFIRST);
	}
	engine->RegisterObjectBehaviour(classname.c_str(), asBEHAVE_ADDREF, "void f()", asMETHOD(datastream, duplicate), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(classname.c_str(), asBEHAVE_RELEASE, "void f()", asMETHOD(datastream, release), asCALL_THISCALL);
	if (classname != "datastream")
		engine->RegisterObjectMethod(classname.c_str(), "datastream@ opImplCast()", asFUNCTION(datastream_cast_to), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datastream", format("%s@ opCast()", classname).c_str(), asFUNCTION(datastream_cast_from<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(classname.c_str(), "bool close(bool close_all = false)", asMETHOD(datastream, close), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool close_all()", asMETHOD(datastream, close_all), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool get_active() const property", asMETHOD(datastream, active), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "uint64 get_available() const property", asMETHOD(datastream, available), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool seek(uint64 offset)", asMETHOD(datastream, seek), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool seek_end(uint64 offset = 0)", asMETHOD(datastream, seek_end), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool seek_relative(int64 offset)", asMETHOD(datastream, seek_relative), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "int64 get_pos() const property", asMETHOD(datastream, get_pos), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool rseek(uint64 offset)", asMETHOD(datastream, rseek), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool rseek_end(uint64 offset = 0)", asMETHOD(datastream, rseek_end), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool rseek_relative(int64 offset)", asMETHOD(datastream, rseek_relative), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "int64 get_rpos() const property", asMETHOD(datastream, get_rpos), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool wseek(uint64 offset)", asMETHOD(datastream, wseek), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool wseek_end(uint64 offset = 0)", asMETHOD(datastream, wseek_end), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool wseek_relative(int64 offset)", asMETHOD(datastream, wseek_relative), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "int64 get_wpos() const property", asMETHOD(datastream, get_wpos), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "string read(uint count = 0)", asMETHODPR(datastream, read, (unsigned int), std::string), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "string read_line()", asMETHOD(datastream, read_line), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "string read_until(const string&in text, bool require_full)", asMETHOD(datastream, read_until), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "uint64 read_7bit_encoded()", asMETHODPR(datastream, read_7bit_encoded, (), uint64_t), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "void read_7bit_encoded(uint64&out integer)", asMETHODPR(datastream, read_7bit_encoded, (uint64_t&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "void write_7bit_encoded(uint64 integer)", asMETHODPR(datastream, write_7bit_encoded, (uint64_t), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "uint write(const string&in data)", asMETHODPR(datastream, write, (const std::string&), unsigned int), asCALL_THISCALL);
	RegisterDatastreamReadwrite<char>(engine, classname, "int8");
	RegisterDatastreamReadwrite<unsigned char>(engine, classname, "uint8");
	RegisterDatastreamReadwrite<int16_t>(engine, classname, "int16");
	RegisterDatastreamReadwrite<uint16_t>(engine, classname, "uint16");
	RegisterDatastreamReadwrite<int>(engine, classname, "int");
	RegisterDatastreamReadwrite<unsigned int>(engine, classname, "uint");
	RegisterDatastreamReadwrite<int64_t>(engine, classname, "int64");
	RegisterDatastreamReadwrite<uint64_t>(engine, classname, "uint64");
	RegisterDatastreamReadwrite<float>(engine, classname, "float");
	RegisterDatastreamReadwrite<double>(engine, classname, "double");
	RegisterDatastreamReadwrite<std::string>(engine, classname, "string");
	engine->RegisterObjectProperty(classname.c_str(), "bool binary", asOFFSET(datastream, binary));
	engine->RegisterObjectProperty(classname.c_str(), "bool autoflush", asOFFSET(datastream, autoflush));
	engine->RegisterObjectProperty(classname.c_str(), "bool skip_eof", asOFFSET(datastream, skip_eof));
	engine->RegisterObjectProperty(classname.c_str(), "bool sync_rw_cursors", asOFFSET(datastream, sync_rw_cursors));
	engine->RegisterObjectMethod(classname.c_str(), "void flush()", asMETHOD(datastream, flush), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool get_good() const property", asMETHOD(datastream, good), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool get_bad() const property", asMETHOD(datastream, bad), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool get_fail() const property", asMETHOD(datastream, fail), asCALL_THISCALL);
	engine->RegisterObjectMethod(classname.c_str(), "bool get_eof() const property", asMETHOD(datastream, eof), asCALL_THISCALL);
}

// Simple open and factory functions for a stream that does not connect to another one, but who's factory function takes arguments that require no extra processing as they are passed.
template <class T, typename... Args>
bool generic_stream_open(datastream* ds, Args... args, f_streamargs) {
	return open_new_stream(ds, new T(args...), p_streamargs);
}
template <class T, typename... Args>
datastream* generic_stream_factory(Args... args, f_streamargs) {
	AutoPtr<datastream> ds(new datastream());
	generic_stream_open<T, Args...>(ds, args..., p_streamargs);
	return ds.duplicate();
}

// The below template functions can handle the basic registration of any generic stream that connects to another one, including those that take arguments. The angelscript registration functions include factories and open functions for such streams, meaning that only custom functions on streams need to be registered. Sadly given my current experience we need to register them twice, once with and once without argument support. Even more sadly each version must have different names otherwise even when using asFUNCTIONPR with angelscript only some compilers complain about ambiguous calls, cross platform+lack of knowledge is exhausting sometimes!
inline bool connect_stream_fail(datastream* ds_connect) {
	ds_connect->release();
	return false;
}
// Some streams throw in their constructor, for example if data can't be decrypted with the given key. The connected stream must be released then too, or its file would stay open.
template <class T, class Source, typename... Args>
T* connect_stream_new(datastream* ds_connect, Source& source, Args&... args) {
	try {
		return new T(source, args...);
	} catch (...) {
		ds_connect->release();
		throw;
	}
}
template <class T>
bool connect_stream_attach(datastream* ds, T* stream, bool read, bool write, const std::string& encoding, int byteorder, datastream* ds_connect) {
	try {
		return open_new_stream(ds, stream, read, write, p_streamargs, ds_connect);
	} catch (...) {
		ds_connect->release();
		throw;
	}
}
template <class T, class S>
bool connect_stream_open_argless(datastream* ds, datastream* ds_connect, f_streamargs) {
	if (!ds_connect)
		return false;
	T* stream;
	if constexpr(std::is_same<S, std::istream>::value) {
		if (!ds_connect->get_istr())
			return connect_stream_fail(ds_connect);
		stream = connect_stream_new<T>(ds_connect, *ds_connect->get_istr());
		if (!connect_stream_attach(ds, stream, true, false, p_streamargs, ds_connect))
			return connect_stream_fail(ds_connect);
		return true;
	} else if constexpr(std::is_same<S, std::ostream>::value) {
		if (!ds_connect->get_ostr())
			return connect_stream_fail(ds_connect);
		stream = connect_stream_new<T>(ds_connect, *ds_connect->get_ostr());
		if (!connect_stream_attach(ds, stream, false, true, p_streamargs, ds_connect))
			return connect_stream_fail(ds_connect);
		return true;
	} else if constexpr(std::is_same<S, std::iostream>::value) {
		if (!ds_connect->get_iostr())
			return connect_stream_fail(ds_connect);
		stream = connect_stream_new<T>(ds_connect, *ds_connect->get_iostr());
		if (!connect_stream_attach(ds, stream, true, true, p_streamargs, ds_connect))
			return connect_stream_fail(ds_connect);
		return true;
	}
	return false;
}
template <class T, class S>
datastream* connect_stream_factory_argless(datastream* ds_connect, f_streamargs) {
	datastream* ds = new datastream();
	bool success;
	try {
		success = connect_stream_open_argless<T, S>(ds, ds_connect, p_streamargs);
	} catch (...) {
		ds->release();
		throw;
	}
	if (!success) {
		ds->release();
		throw InvalidArgumentException("Unable to attach given stream");
	}
	return ds;
}
template <class T, datastream_factory_type factory, class S>
void RegisterDatastreamType(asIScriptEngine* engine, const std::string& classname) {
	RegisterDatastreamType<T, factory>(engine, classname);
	engine->RegisterObjectBehaviour(classname.c_str(), asBEHAVE_FACTORY, format("%s@ s(datastream@ stream, const string&in encoding = \"\", int byteorder = 1)", classname).c_str(), asFUNCTION((connect_stream_factory_argless<T, S>)), asCALL_CDECL);
	engine->RegisterObjectMethod(classname.c_str(), "bool open(datastream@ stream, const string&in encoding = \"\", int byteorder = 1)", asFUNCTION((connect_stream_open_argless<T, S>)), asCALL_CDECL_OBJFIRST);
}
template <class T, class S, typename... Args>
bool connect_stream_open(datastream* ds, datastream* ds_connect, Args... args, f_streamargs) {
	if (!ds_connect)
		return false;
	T* stream;
	if constexpr(std::is_same<S, std::istream>::value) {
		if (!ds_connect->get_istr())
			return connect_stream_fail(ds_connect);
		stream = connect_stream_new<T>(ds_connect, *ds_connect->get_istr(), args...);
		if (!connect_stream_attach(ds, stream, true, false, p_streamargs, ds_connect))
			return connect_stream_fail(ds_connect);
		return true;
	} else if constexpr(std::is_same<S, std::ostream>::value) {
		if (!ds_connect->get_ostr())
			return connect_stream_fail(ds_connect);
		stream = connect_stream_new<T>(ds_connect, *ds_connect->get_ostr(), args...);
		if (!connect_stream_attach(ds, stream, false, true, p_streamargs, ds_connect))
			return connect_stream_fail(ds_connect);
		return true;
	} else if constexpr(std::is_same<S, std::iostream>::value) {
		if (!ds_connect->get_iostr())
			return connect_stream_fail(ds_connect);
		stream = connect_stream_new<T>(ds_connect, *ds_connect->get_iostr(), args...);
		if (!connect_stream_attach(ds, stream, true, true, p_streamargs, ds_connect))
			return connect_stream_fail(ds_connect);
		return true;
	}
	return false;
}
template <class T, class S, typename... Args>
datastream* connect_stream_factory(datastream* ds_connect, Args... args, f_streamargs) {
	datastream* ds = new datastream();
	bool success;
	try {
		success = connect_stream_open<T, S, Args...>(ds, ds_connect, args..., p_streamargs);
	} catch (...) {
		ds->release();
		throw;
	}
	if (!success) {
		ds->release();
		throw InvalidArgumentException("Unable to attach given stream");
	}
	return ds;
}
template <class T, datastream_factory_type factory, class S, typename... Args>
void RegisterDatastreamType(asIScriptEngine* engine, const std::string& classname, const std::string& arg_types) {
	RegisterDatastreamType<T, factory>(engine, classname);
	engine->RegisterObjectBehaviour(classname.c_str(), asBEHAVE_FACTORY, format("%s@ s(datastream@ stream, %s, const string&in encoding = \"\", int byteorder = 1)", classname, arg_types).c_str(), asFUNCTION((connect_stream_factory<T, S, Args...>)), asCALL_CDECL);
	engine->RegisterObjectMethod(classname.c_str(), format("bool open(datastream@ stream, %s, const string&in encoding = \"\", int byteorder = 1)", arg_types).c_str(), asFUNCTION((connect_stream_open<T, S, Args...>)), asCALL_CDECL_OBJFIRST);
}
template <class T>
void RegisterInputDatastreamType(asIScriptEngine* engine, const std::string& classname) { RegisterDatastreamType<T, datastream_factory_closed, std::istream>(engine, classname); }
template <class T>
void RegisterOutputDatastreamType(asIScriptEngine* engine, const std::string& classname) { RegisterDatastreamType<T, datastream_factory_closed, std::ostream>(engine, classname); }
template <class T, typename... Args>
void RegisterInputDatastreamType(asIScriptEngine* engine, const std::string& classname, const std::string& arg_types) { RegisterDatastreamType<T, datastream_factory_closed, std::istream, Args...>(engine, classname, arg_types); }
template <class T, typename... Args>
void RegisterOutputDatastreamType(asIScriptEngine* engine, const std::string& classname, const std::string& arg_types) { RegisterDatastreamType<T, datastream_factory_closed, std::ostream, Args...>(engine, classname, arg_types); }

// In regards to additional Angelscript function registration, we shall use asCALL_CDECL_OBJFIRST to avoid actually modifying or deriving from classes.
// FileStream
static std::mutex g_open_files_mutex;
static std::unordered_set<FileStream*> g_open_files;
class script_file_stream : public FileStream {
public:
	script_file_stream(const std::string& path, std::ios::openmode mode) : FileStream(path, mode) {
		std::lock_guard<std::mutex> l(g_open_files_mutex);
		g_open_files.insert(this);
	}
	~script_file_stream() {
		std::lock_guard<std::mutex> l(g_open_files_mutex);
		g_open_files.erase(this);
	}
};
void flush_open_files() {
	std::lock_guard<std::mutex> l(g_open_files_mutex);
	for (FileStream* f : g_open_files) f->flush();
}
bool file_stream_open(datastream* ds, const std::string& path, const std::string& mode, f_streamargs) {
	std::ios::openmode m = std::ios::binary;
	for (char c : mode) {
		if (c == 'b')
			continue;
		else if (c == 'r')
			m |= std::ios::in;
		else if (c == 'w')
			m |= std::ios::out | std::ios::trunc;
		else if (c == 'a')
			m |= std::ios::out | std::ios::app;
		else if (c == '+')
			m |= std::ios::in | std::ios::out | std::ios::ate;
	}
	if ((m & std::ios::in) == 0 && (m & std::ios::out) == 0) {
		set_last_error(LAST_ERROR_INVALID_ARGUMENT, "\"" + mode + "\" isn't a mode to open a file with");
		return false;
	}
	try {
		if (m & std::ios::out) prepare_asset_for_writing(path, (m & std::ios::trunc) == 0);
		else if (find_asset(path)) return open_new_stream(ds, new sdl_file_input_stream(path), true, false, p_streamargs);
		return open_new_stream(ds, new script_file_stream(path, m), (m & std::ios::in) != 0, (m & std::ios::out) != 0, p_streamargs);
	} catch (FileException& e) {
		set_last_error(e, path);
		return false;
	} catch (PathSyntaxException& e) { // The filename contains characters that the system doesn't allow.
		set_last_error(e, path);
		return false;
	}
}
datastream* file_stream_factory(const std::string& path, const std::string& mode, f_streamargs) {
	AutoPtr<datastream> ds(new datastream());
	file_stream_open(ds, path, mode, p_streamargs);
	return ds.duplicate();
}
uint64_t file_stream_size(datastream* ds) {
	FileStream* stream = dynamic_cast<FileStream*>(ds->stream());
	if (stream) return stream->size();
	sdl_file_ios* asset = dynamic_cast<sdl_file_ios*>(ds->stream());
	return asset ? asset->size() : 0;
}

// stringstream.
bool stringstream_open(datastream* ds, const std::string& initial = "", f_streamargs) {
	return open_new_stream(ds, new std::stringstream(initial), p_streamargs);
}
datastream* stringstream_factory(const std::string& initial, const std::string& encoding, int byteorder = BinaryReader::NATIVE_BYTE_ORDER) {
	AutoPtr<datastream> ds(new datastream());
	stringstream_open(ds, initial, encoding, byteorder);
	return ds.duplicate();
}
datastream* stringstream_implicit_factory(const std::string& initial = "") {
	datastream* ds = new datastream();
	stringstream_open(ds, initial, "", BinaryReader::NATIVE_BYTE_ORDER);
	return ds;
}
std::string stringstream_str(datastream* ds) {
	std::stringstream* ss = dynamic_cast<std::stringstream*>(ds->stream());
	return ss ? ss->str() : "";
}
void stringstream_str_set(datastream* ds, const std::string& new_data) {
	std::stringstream* ss = dynamic_cast<std::stringstream*>(ds->stream());
	if (!ss) return;
	ss->str(new_data);
}
// duplicating_reader/writer, in Poco known as TeeStream.
void duplicating_stream_close(datastream* ds) {
	std::vector<datastream*>* streams = (std::vector<datastream*>*)ds->user;
	if (!streams)
		return;
	for (datastream* s : *streams)
		s->release();
	delete streams;
}
datastream* duplicating_stream_add(datastream* ds, datastream* ds_connect) {
	ds->duplicate();
	if (!ds_connect)
		return ds;
	TeeIOS* ios = dynamic_cast<TeeIOS*>(ds->stream());
	std::ostream* ostr = ds_connect->get_ostr();
	if (!ios || !ostr) {
		ds->release();
		ds_connect->release();
		throw InvalidArgumentException(!ios ? "not a duplicating reader or writer" : "non-writer was connected to duplicator");
	}
	if (!ds->connect_output(ds_connect)) {
		ds->release();
		ds_connect->release();
		throw InvalidArgumentException("a stream can't duplicate to itself");
	}
	std::vector<datastream*>* streams = ds->user ? (std::vector<datastream*>*)ds->user : new std::vector<datastream*>;
	streams->push_back(ds_connect);
	ios->addStream(*ostr);
	if (!ds->user) {
		ds->user = streams;
		ds->set_close_callback(duplicating_stream_close);
	}
	return ds;
}
void RegisterDuplicatingStream(asIScriptEngine* engine) {
	RegisterInputDatastreamType<TeeInputStream>(engine, "duplicating_reader");
	engine->RegisterObjectMethod("duplicating_reader", "duplicating_reader@ opAdd(datastream@ stream)", asFUNCTION(duplicating_stream_add), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("duplicating_reader", "duplicating_reader@ opAddAssign(datastream@ stream)", asFUNCTION(duplicating_stream_add), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("duplicating_reader", "duplicating_reader@ add(datastream@ stream)", asFUNCTION(duplicating_stream_add), asCALL_CDECL_OBJFIRST);
	RegisterDatastreamType<TeeOutputStream, datastream_factory_opened, std::ostream>(engine, "duplicating_writer");
	engine->RegisterObjectMethod("duplicating_writer", "duplicating_writer@ opAdd(datastream@ stream)", asFUNCTION(duplicating_stream_add), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("duplicating_writer", "duplicating_writer@ opAddAssign(datastream@ stream)", asFUNCTION(duplicating_stream_add), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("duplicating_writer", "duplicating_writer@ add(datastream@ stream)", asFUNCTION(duplicating_stream_add), asCALL_CDECL_OBJFIRST);
}

// counting streams
std::streamsize counting_stream_chars(datastream* ds) {
	CountingIOS* ios = dynamic_cast<CountingIOS*>(ds->stream());
	return ios ? ios->chars() : -1;
}
std::streamsize counting_stream_lines(datastream* ds) {
	CountingIOS* ios = dynamic_cast<CountingIOS*>(ds->stream());
	return ios ? ios->lines() : -1;
}
std::streamsize counting_stream_pos(datastream* ds) {
	CountingIOS* ios = dynamic_cast<CountingIOS*>(ds->stream());
	return ios ? ios->pos() : -1;
}
std::streamsize counting_stream_get_current_line(datastream* ds) {
	CountingIOS* ios = dynamic_cast<CountingIOS*>(ds->stream());
	return ios ? ios->getCurrentLineNumber() : -1;
}
void counting_stream_reset(datastream* ds) {
	CountingIOS* ios = dynamic_cast<CountingIOS*>(ds->stream());
	if (ios)
		ios->reset();
}
void counting_stream_set_current_line(datastream* ds, std::streamsize value) {
	CountingIOS* ios = dynamic_cast<CountingIOS*>(ds->stream());
	if (ios)
		ios->setCurrentLineNumber(value);
}
void counting_stream_add_chars(datastream* ds, std::streamsize value) {
	CountingIOS* ios = dynamic_cast<CountingIOS*>(ds->stream());
	if (ios)
		ios->addChars(value);
}
void counting_stream_add_lines(datastream* ds, std::streamsize value) {
	CountingIOS* ios = dynamic_cast<CountingIOS*>(ds->stream());
	if (ios)
		ios->addLines(value);
}
void counting_stream_add_pos(datastream* ds, std::streamsize value) {
	CountingIOS* ios = dynamic_cast<CountingIOS*>(ds->stream());
	if (ios)
		ios->addPos(value);
}
template <class T, class S>
void RegisterCountingStream(asIScriptEngine* engine, const std::string& type) {
	RegisterDatastreamType<T, datastream_factory_closed, S>(engine, type);
	engine->RegisterObjectMethod(type.c_str(), "int64 get_chars() property", asFUNCTION(counting_stream_chars), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "int64 get_lines() property", asFUNCTION(counting_stream_lines), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "int64 get_current_line() property", asFUNCTION(counting_stream_get_current_line), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "void reset()", asFUNCTION(counting_stream_reset), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "void set_current_line(int64 line)", asFUNCTION(counting_stream_set_current_line), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "void add_chars(int64 count)", asFUNCTION(counting_stream_add_chars), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "void add_lines(int64 count)", asFUNCTION(counting_stream_add_lines), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type.c_str(), "void add_pos(int64 count)", asFUNCTION(counting_stream_add_pos), asCALL_CDECL_OBJFIRST);
}

// Wrappers around cin, cout and cerr from the stl. The first function just performs any common setup used for all 3 streams.
datastream* dscmd(datastream* ds) {
	ds->no_close = true;
	ds->binary = false;
	return ds;
}
// Todo: evaluate for sure whether these streams are being destroyed in the correct manner on application exit. This is low priority because the operating system should clean up for us on exit and there is no way for this to produce a serious memory leak if it does at all, but if we run into any issues, check here.
datastream* get_cin() {
	if (!g_ds_cin)
		g_ds_cin = dscmd(new datastream(&std::cin));
	g_ds_cin->duplicate();
	return g_ds_cin;
}
datastream* get_cout() {
	if (!g_ds_cout)
		g_ds_cout = dscmd(new datastream(&std::cout));
	g_ds_cout->duplicate();
	return g_ds_cout;
}
datastream* get_cerr() {
	if (!g_ds_cerr)
		g_ds_cerr = dscmd(new datastream(&std::cerr));
	g_ds_cerr->duplicate();
	return g_ds_cerr;
}

void RegisterScriptDatastreams(asIScriptEngine* engine) {
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->RegisterEnum("compression_method");
	engine->RegisterEnumValue("compression_method", "COMPRESSION_METHOD_ZLIB", DeflatingStreamBuf::STREAM_ZLIB);
	engine->RegisterEnumValue("compression_method", "COMPRESSION_METHOD_GZIP", DeflatingStreamBuf::STREAM_GZIP);
	engine->RegisterEnum("datastream_byte_order");
	engine->RegisterEnumValue("datastream_byte_order", "STREAM_BYTE_ORDER_NATIVE", BinaryReader::NATIVE_BYTE_ORDER);
	engine->RegisterEnumValue("datastream_byte_order", "STREAM_BYTE_ORDER_BIG_ENDIAN", BinaryReader::BIG_ENDIAN_BYTE_ORDER);
	engine->RegisterEnumValue("datastream_byte_order", "STREAM_BYTE_ORDER_NETWORK", BinaryReader::NETWORK_BYTE_ORDER);
	engine->RegisterEnumValue("datastream_byte_order", "STREAM_BYTE_ORDER_LITTLE_ENDIAN", BinaryReader::LITTLE_ENDIAN_BYTE_ORDER);
	engine->SetDefaultNamespace("spec");
	engine->RegisterGlobalProperty("const string NEWLINE_DEFAULT", (void*)&LineEnding::NEWLINE_DEFAULT);
	engine->RegisterGlobalProperty("const string NEWLINE_CR", (void*)&LineEnding::NEWLINE_CR);
	engine->RegisterGlobalProperty("const string NEWLINE_CRLF", (void*)&LineEnding::NEWLINE_CRLF);
	engine->RegisterGlobalProperty("const string NEWLINE_LF", (void*)&LineEnding::NEWLINE_LF);
	engine->SetDefaultNamespace("");
	RegisterDatastreamType<std::stringstream, datastream_factory_none>(engine, "datastream");
	engine->RegisterObjectBehaviour("datastream", asBEHAVE_FACTORY, "datastream@ d(const string&in initial_data = \"\")", asFUNCTION(stringstream_implicit_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour("datastream", asBEHAVE_FACTORY, "datastream@ d(const string&in initial_data, const string&in encoding, int byteorder = STREAM_BYTE_ORDER_NATIVE)", asFUNCTION(stringstream_factory), asCALL_CDECL);
	engine->RegisterObjectMethod("datastream", "bool open(const string&in initial_data = \"\", const string&in encoding = \"\", int byteorder = STREAM_BYTE_ORDER_NATIVE)", asFUNCTION(stringstream_open), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datastream", "string str()", asFUNCTION(stringstream_str), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("datastream", "void str(const string&in new_data)", asFUNCTION(stringstream_str_set), asCALL_CDECL_OBJFIRST);
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_TERMINAL);
	engine->RegisterGlobalFunction("datastream@ get_cin() property", asFUNCTION(get_cin), asCALL_CDECL);
	engine->RegisterGlobalFunction("datastream@ get_cout() property", asFUNCTION(get_cout), asCALL_CDECL);
	engine->RegisterGlobalFunction("datastream@ get_cerr() property", asFUNCTION(get_cerr), asCALL_CDECL);
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_FS);
	RegisterDatastreamType<FileStream, datastream_factory_closed>(engine, "file");
	engine->RegisterObjectBehaviour("file", asBEHAVE_FACTORY, "file@ d(const string&in path, const string&in mode, const string&in encoding = \"\", int byteorder = 1)", asFUNCTION(file_stream_factory), asCALL_CDECL);
	engine->RegisterObjectMethod("file", "bool open(const string&in path, const string&in mode, const string&in encoding = \"\", int byteorder = 1)", asFUNCTION(file_stream_open), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("file", "uint64 get_size() const property", asFUNCTION(file_stream_size), asCALL_CDECL_OBJFIRST);
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_DATA);
	RegisterInputDatastreamType<HexBinaryDecoder>(engine, "hex_decoder");
	RegisterOutputDatastreamType<HexBinaryEncoder>(engine, "hex_encoder");
	RegisterInputDatastreamType<Base32Decoder>(engine, "base32_decoder");
	RegisterOutputDatastreamType<Base32Encoder, bool>(engine, "base32_encoder", "bool padding = true");
	RegisterInputDatastreamType<Base64Decoder, int>(engine, "base64_decoder", "int options = 0");
	RegisterOutputDatastreamType<Base64Encoder, int>(engine, "base64_encoder", "int options = 0");
	RegisterDatastreamType<RandomInputStream>(engine, "random_reader");
	RegisterDatastreamType<NullOutputStream>(engine, "discarding_writer");
	RegisterDuplicatingStream(engine);
	RegisterInputDatastreamType<DeflatingInputStream, DeflatingStreamBuf::StreamType, int>(engine, "deflating_reader", "compression_method compression = COMPRESSION_METHOD_ZLIB, int level = 9");
	RegisterOutputDatastreamType<DeflatingOutputStream, DeflatingStreamBuf::StreamType, int>(engine, "deflating_writer", "compression_method compression = COMPRESSION_METHOD_ZLIB, int level = 9");
	RegisterInputDatastreamType<InflatingInputStream, InflatingStreamBuf::StreamType>(engine, "inflating_reader", "compression_method compression = COMPRESSION_METHOD_ZLIB");
	RegisterOutputDatastreamType<InflatingOutputStream, InflatingStreamBuf::StreamType>(engine, "inflating_writer", "compression_method compression = COMPRESSION_METHOD_ZLIB");
	RegisterCountingStream<CountingInputStream, std::istream>(engine, "counting_reader");
	RegisterCountingStream<CountingOutputStream, std::ostream>(engine, "counting_writer");
	RegisterInputDatastreamType<InputLineEndingConverter, const std::string&>(engine, "line_converting_reader", "const string&in line_ending = spec::NEWLINE_DEFAULT");
	RegisterOutputDatastreamType<OutputLineEndingConverter, const std::string&>(engine, "line_converting_writer", "const string&in line_ending = spec::NEWLINE_DEFAULT");
	RegisterOutputDatastreamType<chacha_ostream, const std::string&>(engine, "asset_encryptor", "string& in key");
	RegisterInputDatastreamType<chacha_istream, const std::string&>(engine, "asset_decryptor", "const string& in key");
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_RAW_MEMORY);
	RegisterDatastreamType<MemoryInputStream, datastream_factory_closed>(engine, "memory_reader");
	engine->RegisterObjectBehaviour("memory_reader", asBEHAVE_FACTORY, "memory_reader@ d(uint64 address, uint64 size, const string&in encoding = \"\", int byteorder = 1)", asFUNCTION((generic_stream_factory<MemoryInputStream, const char*, size_t>)), asCALL_CDECL);
	engine->RegisterObjectMethod("memory_reader", "bool open(uint64 address, uint64 size, const string&in encoding = \"\", int byteorder = 1)", asFUNCTION((generic_stream_open<MemoryInputStream, const char*, size_t>)), asCALL_CDECL_OBJFIRST);
	RegisterDatastreamType<MemoryOutputStream, datastream_factory_closed>(engine, "memory_writer");
	engine->RegisterObjectBehaviour("memory_writer", asBEHAVE_FACTORY, "memory_writer@ d(uint64 address, uint64 size, const string&in encoding = \"\", int byteorder = 1)", asFUNCTION((generic_stream_factory<MemoryOutputStream, char*, size_t>)), asCALL_CDECL);
	engine->RegisterObjectMethod("memory_writer", "bool open(uint64 address, uint64 size, const string&in encoding = \"\", int byteorder = 1)", asFUNCTION((generic_stream_open<MemoryOutputStream, char*, size_t>)), asCALL_CDECL_OBJFIRST);
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
}
