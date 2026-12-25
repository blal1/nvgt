/* debug_adapter.cpp - implementation of the Debug Adapter Protocol, with which editors debug scripts
 *
 * The protocol is described at https://microsoft.github.io/debug-adapter-protocol
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2026 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
*/

#ifndef NVGT_STUB
#ifdef _WIN32
	#ifndef NOMINMAX
		#define NOMINMAX
	#endif
	#include <winsock2.h> // Must come before windows.h, Poco uses it.
	#include <windows.h>
	#include <fcntl.h>
	#include <io.h>
#else
	#include <fcntl.h>
	#include <unistd.h>
#endif
#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <climits>
#include <cstdio>
#include <cstring>
#include <deque>
#include <functional>
#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <unordered_map>
#include <utility>
#include <Poco/File.h>
#include <Poco/JSON/Array.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/Parser.h>
#include <Poco/Net/ServerSocket.h>
#include <Poco/Net/SocketAddress.h>
#include <Poco/Net/StreamSocket.h>
#include <Poco/Path.h>
#include <Poco/Thread.h>
#include <Poco/UTF8String.h>
#include <SDL3/SDL.h>
#include <debugger.h>
#include <scriptarray.h>
#include <scriptdictionary.h>
#include "debug_adapter.h"
#include "exception_text.h"
#include "nvgt.h"
#include "nvgt_angelscript.h"
#include "threading.h"
#include "version.h"

using std::string;
using Poco::JSON::Array;
using Poco::JSON::Object;
using Poco::Dynamic::Var;

void Exit(int retcode); // nvgt_angelscript.cpp

namespace {
typedef std::chrono::steady_clock steady;
constexpr int MAX_MESSAGE_SIZE = 16 * 1024 * 1024;
constexpr int MAX_HEADER_SIZE = 4096;

Object::Ptr object(std::initializer_list<std::pair<const char*, Var>> members = {}) {
	Object::Ptr o = new Object;
	for (const auto& m : members) o->set(m.first, m.second);
	return o;
}
template <class T> T get(const Object::Ptr& o, const char* key, const T& fallback) {
	try {
		if (o && o->has(key) && !o->isNull(key)) return o->get(key).convert<T>();
	} catch (Poco::Exception&) {}
	return fallback;
}
Object::Ptr get_object(const Object::Ptr& o, const char* key) { return o ? o->getObject(key) : Object::Ptr(); }
Array::Ptr get_array(const Object::Ptr& o, const char* key) { return o ? o->getArray(key) : Array::Ptr(); }

// Returns how many bytes the UTF-8 character at the beginning of s has, 0 if it isn't valid or -1 if it isn't complete.
int utf8_length(const char* s, size_t size) {
	const unsigned char* p = (const unsigned char*)s;
	if (p[0] < 0x80) return 1;
	const int length = p[0] >= 0xc2 && p[0] <= 0xdf ? 2 : (p[0] & 0xf0) == 0xe0 ? 3 : p[0] >= 0xf0 && p[0] <= 0xf4 ? 4 : 0;
	for (int i = 1; i < length; i++) {
		if (size_t(i) >= size) return -1;
		if ((p[i] & 0xc0) != 0x80) return 0;
		if (i == 1 && (p[0] == 0xe0 && p[1] < 0xa0 || p[0] == 0xed && p[1] > 0x9f || p[0] == 0xf0 && p[1] < 0x90 || p[0] == 0xf4 && p[1] > 0x8f)) return 0;
	}
	return length;
}
// Strings of scripts can contain anything, but the messages must be valid UTF-8. If rest is given, it receives a character at the end that isn't complete yet.
string valid_utf8(const string& s, string* rest = nullptr) {
	string result;
	result.reserve(s.size());
	for (size_t i = 0; i < s.size();) {
		int length = utf8_length(&s[i], s.size() - i);
		if (length < 0 && rest) {
			*rest = s.substr(i);
			break;
		}
		if (length < 1) {
			result += "\xef\xbf\xbd";
			i++;
		} else {
			result.append(s, i, length);
			i += length;
		}
	}
	return result;
}

// The connection to the editor.
class transport {
public:
	virtual ~transport() {}
	virtual bool open() = 0; // Waits for an editor, returns false if there will be no other.
	virtual int read(char* data, int size) = 0; // Returns less than 1 when the connection has ended.
	virtual bool write(const char* data, int size) = 0;
	virtual void close() = 0;
};
class stdio_transport : public transport {
	bool opened = false;
	#ifdef _WIN32
	HANDLE in = INVALID_HANDLE_VALUE, out = INVALID_HANDLE_VALUE;
	#else
	int in = -1, out = -1;
	#endif
public:
	// Takes the streams away from the script, which gets an empty input.
	bool take() {
		fflush(stdout);
		#ifdef _WIN32
		HANDLE process = GetCurrentProcess();
		if (!DuplicateHandle(process, GetStdHandle(STD_INPUT_HANDLE), process, &in, 0, FALSE, DUPLICATE_SAME_ACCESS) || !DuplicateHandle(process, GetStdHandle(STD_OUTPUT_HANDLE), process, &out, 0, FALSE, DUPLICATE_SAME_ACCESS)) return false;
		int null = _open("NUL", _O_RDONLY | _O_NOINHERIT);
		if (null < 0 || _dup2(null, 0) < 0) return false;
		_close(null);
		#else
		in = fcntl(0, F_DUPFD_CLOEXEC, 3);
		out = fcntl(1, F_DUPFD_CLOEXEC, 3);
		int null = ::open("/dev/null", O_RDONLY);
		if (in < 0 || out < 0 || null < 0 || dup2(null, 0) < 0) return false;
		::close(null);
		#endif
		return true;
	}
	bool open() override { return !std::exchange(opened, true); }
	int read(char* data, int size) override {
		#ifdef _WIN32
		DWORD got = 0;
		return ReadFile(in, data, size, &got, nullptr) ? got : 0;
		#else
		return ::read(in, data, size);
		#endif
	}
	bool write(const char* data, int size) override {
		while (size > 0) {
			#ifdef _WIN32
			DWORD written = 0;
			if (!WriteFile(out, data, size, &written, nullptr)) return false;
			#else
			int written = ::write(out, data, size);
			if (written < 0) return false;
			#endif
			data += written;
			size -= written;
		}
		return true;
	}
	void close() override {}
};
class tcp_transport : public transport {
	Poco::Net::ServerSocket server;
	Poco::Net::StreamSocket socket;
	std::mutex mutex; // Protects which socket is used, not its use.
	Poco::Net::StreamSocket current() {
		std::lock_guard<std::mutex> l(mutex);
		return socket;
	}
public:
	tcp_transport(int port) { server.bind(Poco::Net::SocketAddress("127.0.0.1", port), false); server.listen(1); } // Anyone who can connect can execute code, so this must never be reachable from another computer.
	int port() { return server.address().port(); }
	bool open() override {
		try {
			Poco::Net::StreamSocket s = server.acceptConnection();
			s.setNoDelay(true);
			std::lock_guard<std::mutex> l(mutex);
			socket = s;
			return true;
		} catch (Poco::Exception&) { return false; }
	}
	int read(char* data, int size) override {
		try {
			return current().receiveBytes(data, size);
		} catch (Poco::Exception&) { return 0; }
	}
	bool write(const char* data, int size) override {
		try {
			Poco::Net::StreamSocket s = current();
			while (size > 0) {
				int sent = s.sendBytes(data, size);
				if (sent < 1) return false;
				data += sent;
				size -= sent;
			}
			return true;
		} catch (Poco::Exception&) { return false; }
	}
	void close() override {
		try {
			current().shutdown();
		} catch (Poco::Exception&) {}
	}
};

// Replaces stdout or stderr with a pipe, so that anything written there is sent to the editor, even by plugins and other programs that the script starts.
class output_capture {
	static constexpr char MARK[] = "\x1a\x02nvgt-debug-adapter-sync\x03";
	int fd, original, pipe_end = -1;
	std::function<void(const string&)> callback;
	std::mutex mutex;
	std::condition_variable marked;
	unsigned int marks_written = 0, marks_read = 0;
	static int write_fd(int fd, const char* data, int size) {
		#ifdef _WIN32
		return _write(fd, data, size);
		#else
		return ::write(fd, data, size);
		#endif
	}
	void run() {
		constexpr size_t mark_size = sizeof(MARK) - 1;
		string pending;
		char buffer[8192];
		for (;;) {
			#ifdef _WIN32
			int got = _read(pipe_end, buffer, sizeof(buffer));
			#else
			int got = ::read(pipe_end, buffer, sizeof(buffer));
			#endif
			if (got < 1) return;
			pending.append(buffer, got);
			for (size_t pos; (pos = pending.find(MARK, 0, mark_size)) != string::npos;) {
				emit(pending.substr(0, pos));
				pending.erase(0, pos + mark_size);
				std::lock_guard<std::mutex> l(mutex);
				marks_read++;
				marked.notify_all();
			}
			size_t keep = std::min(pending.size(), mark_size - 1); // The beginning of a mark may be at the end.
			while (keep > 0 && pending.compare(pending.size() - keep, keep, MARK, keep) != 0) keep--;
			string text = pending.substr(0, pending.size() - keep), rest;
			valid_utf8(text, &rest);
			emit(rest.empty() ? text : text.substr(0, text.size() - rest.size()));
			pending = rest + pending.substr(pending.size() - keep);
		}
	}
	void emit(const string& text) {
		if (text.empty()) return;
		if (original >= 0) write_fd(original, text.data(), text.size());
		callback(valid_utf8(text));
	}
public:
	output_capture(FILE* file, int fd, bool keep_original, std::function<void(const string&)> callback) : fd(fd), original(-1), callback(callback) {
		fflush(file);
		int ends[2];
		#ifdef _WIN32
		if (keep_original) original = _dup(fd);
		if (_pipe(ends, 65536, _O_BINARY | _O_NOINHERIT) != 0) return;
		_dup2(ends[1], fd);
		_close(ends[1]);
		#else
		if (keep_original) original = fcntl(fd, F_DUPFD_CLOEXEC, 3);
		if (pipe(ends) != 0) return;
		fcntl(ends[0], F_SETFD, FD_CLOEXEC);
		dup2(ends[1], fd);
		::close(ends[1]);
		#endif
		setvbuf(file, nullptr, _IONBF, 0); // Output to a pipe would otherwise only arrive once there is a lot of it.
		pipe_end = ends[0];
		std::thread([this] { run(); }).detach();
	}
	// Waits until everything written so far has been sent.
	void sync() {
		if (pipe_end < 0) return;
		std::unique_lock<std::mutex> l(mutex);
		const unsigned int mark = ++marks_written;
		l.unlock();
		if (write_fd(fd, MARK, sizeof(MARK) - 1) < 1) return;
		l.lock();
		marked.wait_for(l, std::chrono::milliseconds(500), [&] { return int(marks_read - mark) >= 0; });
	}
};

struct section_info { // A file, or a name that the script gave to code it adds to a script_module.
	string path; // Empty if there is no such file.
	string name;
	string key; // What paths are compared by.
};
struct breakpoint {
	int id = 0;
	string key; // As in section_info, or only the name of the file if the script itself set the breakpoint.
	string path, name;
	bool name_only = false, function = false, verified = false;
	bool from_script = false;
	int requested = 0, line = 0;
	string condition, hit_condition, log;
	int hits = 0;
	std::shared_ptr<struct compiled_code> compiled_condition;
};
// A value in the memory of the script, as addressed by most functions of Angelscript: a handle is given by the address of the handle, any other object by its own address.
struct script_value {
	void* ptr = nullptr;
	int type_id = asTYPEID_VOID;
	bool is_const = false;
};
struct code_parameter {
	enum { LOCAL, THIS_MEMBER, THIS_OBJECT, TARGET } kind;
	string name;
};
// An expression turned into a function, whose parameters are the local variables and properties that it uses.
struct compiled_code {
	asIScriptFunction* func = nullptr;
	int in_function = 0; // Which function the names were looked up in.
	string text;
	std::vector<code_parameter> parameters;
	~compiled_code() { if (func) func->Release(); }
};
struct held_object {
	void* ptr;
	asITypeInfo* type;
};
struct frame_info {
	asIScriptContext* ctx;
	uint32_t level;
};
struct variable_container {
	enum { LOCALS, GLOBALS, VALUE } kind;
	frame_info frame;
	script_value value; // For VALUE, not a handle but the object.
	string expression; // Evaluates to the container if not empty.
	bool held = false; // Whether the object can't be destroyed before the script continues.
	unsigned int generation = 0;
};
struct named_value {
	string name, expression;
	script_value value;
};
struct script_thread_info {
	string name;
	asIScriptContext* paused = nullptr; // Set while the thread waits at a line, only then can its context be used.
};
struct thread_state {
	int id = 0;
	bool evaluating = false;
	steady::time_point deadline;
	bool has_deadline = false;
	script_value result; // Of the last evaluated expression.
};
thread_local thread_state g_thread_state;

struct debug_error { string text; };

class debug_adapter : public CDebugger {
	enum step_action { NO_STEP, STEP_IN, STEP_NEXT, STEP_RETURN, STEP_ENTRY };
	std::unique_ptr<transport> connection;
	std::unique_ptr<output_capture> out, err;
	std::mutex send_mutex;
	int sequence = 0;
	string start_directory;

	std::mutex mutex; // Protects everything until the next comment.
	std::condition_variable changed;
	std::deque<Object::Ptr> queue; // Requests to be handled by a thread that executes the script.
	std::map<int, script_thread_info> threads;
	int next_thread = 2; // 1 is the main thread.
	bool connected = false, initialized = false, start_requested = false, start_allowed = false, compiled = false;
	bool launched = false; // The editor started the program and ends it, rather than having connected to it.
	bool stopped = false, resume_requested = false, handling = false, ended = false;
	Object::Ptr start_request, start_arguments;
	string exception_text;
	bool exception_caught = false;
	int pause_thread = 0;
	steady::time_point pause_time;

	std::atomic<bool> session = false; // Whether an editor is debugging the script at this moment.
	std::atomic<bool> stopped_hint = false, pausing = false, terminating = false, ending = false, has_queue = false, resolve_pending = false, has_breakpoints = false;
	std::atomic<bool> abort_evaluation = false;
	std::atomic<bool> break_all_exceptions = false, break_uncaught_exceptions = false;
	std::atomic<int> step = NO_STEP;
	std::atomic<int> step_thread = 0;
	std::atomic<asIScriptContext*> step_context = nullptr;
	std::atomic<uint32_t> step_depth = 0;
	bool lines_from_1 = true, columns_from_1 = true, invalidated_support = false;

	std::recursive_mutex breakpoints_mutex; // Protects what follows.
	std::list<breakpoint> breakpoints;
	int next_breakpoint = 1;
	std::unordered_map<int, std::vector<breakpoint*>> breakpoint_lines;
	std::unordered_map<const char*, section_info> sections; // Angelscript keeps the names of sections until the engine is destroyed.

	// These are only used by the thread that has paused the script.
	std::vector<frame_info> frames;
	std::vector<variable_container> containers;
	std::vector<held_object> held;
	std::deque<asQWORD> storage; // Handles and numbers that were the result of an expression.
	unsigned int generation = 0;

public:
	debug_adapter() { SetUseSectionFileNameOnly(false); }

	// Messages

	void send(Object::Ptr message) {
		std::lock_guard<std::mutex> l(send_mutex);
		message->set("seq", ++sequence);
		std::ostringstream text;
		message->stringify(text);
		string body = text.str();
		body = "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
		connection->write(body.data(), body.size());
	}
	void send_event(const string& name, const Object::Ptr& body = object()) {
		{
			std::lock_guard<std::mutex> l(mutex);
			if (!connected || !initialized) return;
		}
		send(object({{"type", string("event")}, {"event", name}, {"body", body}}));
	}
	void respond(const Object::Ptr& request, const Object::Ptr& body = Object::Ptr()) {
		Object::Ptr response = object({{"type", string("response")}, {"request_seq", get(request, "seq", 0)}, {"success", true}, {"command", get<string>(request, "command", "")}});
		if (body) response->set("body", body);
		send(response);
	}
	void respond_error(const Object::Ptr& request, const string& text, const string& code = "") {
		string valid = valid_utf8(text), format;
		for (char c : valid) { // Braces stand for variables in this format.
			if (c == '{') format += '(';
			else if (c == '}') format += ')';
			else format += c;
		}
		send(object({{"type", string("response")}, {"request_seq", get(request, "seq", 0)}, {"success", false}, {"command", get<string>(request, "command", "")}, {"message", code.empty() ? valid : code}, {"body", object({{"error", object({{"id", 1}, {"format", format}, {"showUser", true}})}})}}));
	}
	void output(const string& category, const string& text) { send_event("output", object({{"category", category}, {"output", valid_utf8(text)}})); }
	void sync_output() {
		std::cout.flush();
		fflush(stdout);
		std::cerr.flush();
		fflush(stderr);
		if (out) out->sync();
		if (err) err->sync();
	}

	// The thread that receives the messages

	Object::Ptr receive(string& buffer) {
		char data[4096];
		for (;;) {
			size_t end = buffer.find("\r\n\r\n");
			if (end == string::npos ? buffer.size() > MAX_HEADER_SIZE : end > MAX_HEADER_SIZE) return Object::Ptr();
			if (end != string::npos) {
				int length = -1;
				for (size_t pos = 0; pos < end;) {
					size_t line_end = std::min(buffer.find("\r\n", pos), end), colon = buffer.find(':', pos);
					string name = colon < line_end ? buffer.substr(pos, colon - pos) : "";
					// Web pages can send HTTP requests to this computer. Accepting anything else than the 2 known fields would allow them to run code.
					if (Poco::icompare(name, "Content-Length") == 0) {
						colon++;
						while (colon < line_end && buffer[colon] == ' ') colon++;
						auto parsed = std::from_chars(&buffer[colon], &buffer[line_end], length);
						if (parsed.ec != std::errc() || parsed.ptr != &buffer[line_end]) return Object::Ptr();
					} else if (Poco::icompare(name, "Content-Type") != 0) return Object::Ptr();
					pos = line_end + 2;
				}
				if (length < 0 || length > MAX_MESSAGE_SIZE) return Object::Ptr();
				if (buffer.size() >= end + 4 + length) {
					string text = buffer.substr(end + 4, length);
					buffer.erase(0, end + 4 + length);
					try {
						Poco::JSON::Parser parser;
						parser.setDepth(100);
						return parser.parse(text).extract<Object::Ptr>();
					} catch (Poco::Exception&) { return Object::Ptr(); }
				}
			}
			int got = connection->read(data, sizeof(data));
			if (got < 1) return Object::Ptr();
			buffer.append(data, got);
		}
	}
	void run() {
		while (connection->open()) {
			{
				std::lock_guard<std::mutex> l(send_mutex);
				sequence = 0;
			}
			{
				std::lock_guard<std::mutex> l(mutex);
				connected = true;
			}
			string buffer;
			bool terminate = false, disconnected = false;
			while (Object::Ptr message = receive(buffer)) {
				if (get<string>(message, "type", "") != "request") continue;
				if (get<string>(message, "command", "") == "disconnect") {
					terminate = get(get_object(message, "arguments"), "terminateDebuggee", is_launched());
					disconnected = true;
					respond(message);
					break;
				}
				try {
					handle(message);
				} catch (debug_error& e) {
					respond_error(message, e.text);
				} catch (Poco::Exception& e) {
					respond_error(message, ::exception_text(e));
				} catch (std::exception& e) {
					respond_error(message, e.what());
				}
			}
			if (!disconnected) terminate = is_launched(); // The editor has crashed, or was closed.
			std::unique_lock<std::mutex> l(mutex);
			if (!start_requested && !dynamic_cast<stdio_transport*>(connection.get())) { // Not an editor, or one that changed its mind.
				connected = initialized = false;
				l.unlock();
				connection->close();
				continue;
			}
			connected = initialized = false;
			session = false;
			terminate = terminate || !start_requested;
			if (terminate) terminating = true;
			start_requested = start_allowed = true;
			start_request = nullptr;
			queue.clear();
			has_queue = false;
			pausing = false;
			step = NO_STEP;
			abort_evaluation = true;
			resume_requested = true;
			changed.notify_all();
			l.unlock();
			clear_breakpoints();
			connection->close();
			if (!terminate) continue;
			l.lock();
			// The program normally ends by itself now, but it may be busy with something that doesn't return.
			if (!changed.wait_for(l, std::chrono::seconds(3), [&] { return ended; })) _Exit(0);
			return;
		}
	}
	bool is_launched() {
		std::lock_guard<std::mutex> l(mutex);
		return launched || !start_requested;
	}
	void handle(const Object::Ptr& request) {
		const string command = get<string>(request, "command", "");
		const Object::Ptr arguments = get_object(request, "arguments");
		if (command == "initialize") {
			lines_from_1 = get(arguments, "linesStartAt1", true);
			columns_from_1 = get(arguments, "columnsStartAt1", true);
			invalidated_support = get(arguments, "supportsInvalidatedEvent", false);
			if (get<string>(arguments, "pathFormat", "path") != "path") throw debug_error{"Only the path format \"path\" is supported"};
			Array::Ptr filters = new Array;
			filters->add(object({{"filter", string("uncaught")}, {"label", string("Uncaught exceptions")}, {"description", string("Pause when an exception occurs that the script doesn't catch.")}, {"default", true}}));
			filters->add(object({{"filter", string("all")}, {"label", string("All exceptions")}, {"description", string("Pause when an exception occurs, even if the script catches it.")}, {"default", false}}));
			Object::Ptr capabilities = object({{"exceptionBreakpointFilters", filters}});
			for (const char* name : {"supportsConfigurationDoneRequest", "supportsFunctionBreakpoints", "supportsConditionalBreakpoints", "supportsHitConditionalBreakpoints", "supportsLogPoints", "supportsEvaluateForHovers", "supportsSetVariable", "supportsExceptionInfoRequest", "supportsTerminateRequest", "supportTerminateDebuggee", "supportsClipboardContext"}) capabilities->set(name, true);
			respond(request, capabilities);
			std::lock_guard<std::mutex> l(mutex);
			initialized = true;
		} else if (command == "launch" || command == "attach") {
			std::unique_lock<std::mutex> l(mutex);
			if (start_request || session) {
				l.unlock();
				throw debug_error{"A script is already being debugged"};
			}
			start_request = request;
			start_arguments = arguments;
			if (!start_arguments) start_arguments = object();
			launched = command == "launch";
			start_requested = true;
			changed.notify_all();
			const bool again = compiled;
			l.unlock();
			if (again) send_event("initialized");
		} else if (command == "configurationDone") {
			respond(request);
			std::unique_lock<std::mutex> l(mutex);
			Object::Ptr start = std::exchange(start_request, nullptr);
			const bool again = start_allowed;
			session = !get(start_arguments, "noDebug", false);
			l.unlock();
			if (start) respond(start);
			send_event("process", object({{"name", string("NVGT")}, {"isLocalProcess", true}, {"startMethod", string(is_launched() ? "launch" : "attach")}}));
			l.lock();
			std::vector<int> ids;
			for (const auto& i : threads) ids.push_back(i.first);
			start_allowed = true;
			changed.notify_all();
			l.unlock();
			if (again) for (int id : ids) send_event("thread", object({{"reason", string("started")}, {"threadId", id}}));
		} else if (command == "threads") {
			Array::Ptr list = new Array;
			std::unique_lock<std::mutex> l(mutex);
			list->add(object({{"id", 1}, {"name", string("Main thread")}}));
			for (const auto& i : threads) if (i.first != 1) list->add(object({{"id", i.first}, {"name", i.second.name}}));
			l.unlock();
			respond(request, object({{"threads", list}}));
		} else if (command == "pause") {
			{
				std::lock_guard<std::mutex> l(mutex);
				pause_thread = get(arguments, "threadId", 1);
				pause_time = steady::now();
				if (!stopped) pausing = true;
			}
			respond(request);
		} else if (command == "terminate") {
			respond(request);
			std::lock_guard<std::mutex> l(mutex);
			terminating = true;
			session = false;
			step = NO_STEP;
			abort_evaluation = true;
			start_requested = start_allowed = resume_requested = true;
			changed.notify_all();
		} else if (command == "setExceptionBreakpoints") {
			bool all = false, uncaught = false;
			Array::Ptr filters = get_array(arguments, "filters");
			for (size_t i = 0; filters && i < filters->size(); i++) {
				const string filter = filters->getElement<string>(i);
				if (filter == "all") all = true;
				else if (filter == "uncaught") uncaught = true;
			}
			break_all_exceptions = all;
			break_uncaught_exceptions = uncaught;
			respond(request);
		} else if (command == "setBreakpoints" || command == "setFunctionBreakpoints") {
			// To find the lines that have code, all functions of the script are examined, which is only safe on a thread that isn't changing them.
			std::unique_lock<std::mutex> l(mutex);
			if (ended) return respond(request, object({{"breakpoints", Array::Ptr(new Array)}}));
			queue.push_back(request);
			has_queue = true;
			changed.notify_all();
			if (stopped || !start_allowed) return;
			if (changed.wait_for(l, std::chrono::milliseconds(500), [&] { return std::find(queue.begin(), queue.end(), request) == queue.end(); })) return;
			queue.erase(std::find(queue.begin(), queue.end(), request));
			l.unlock();
			set_breakpoints(request, false);
		} else if (command == "stackTrace" || command == "scopes" || command == "variables" || command == "evaluate" || command == "setVariable" || command == "exceptionInfo" || command == "continue" || command == "next" || command == "stepIn" || command == "stepOut") {
			std::unique_lock<std::mutex> l(mutex);
			if (stopped && !resume_requested) {
				queue.push_back(request);
				has_queue = true;
				changed.notify_all();
				return;
			}
			l.unlock();
			respond_error(request, "The script must be paused first", "notStopped");
		} else throw debug_error{"The request " + command + " is not supported"};
	}

	// Starting and ending

	bool start(int port, string& script, std::vector<string>& args) {
		start_directory = Poco::Path::current();
		if (port < 0) {
			auto t = std::make_unique<stdio_transport>();
			if (!t->take()) return false;
			connection = std::move(t);
		} else {
			auto t = std::make_unique<tcp_transport>(port);
			fprintf(stderr, "Waiting for an editor to connect to port %d of this computer\n", t->port());
			fflush(stderr);
			connection = std::move(t);
		}
		out = std::make_unique<output_capture>(stdout, 1, port >= 0, [this](const string& text) { output("stdout", text); });
		err = std::make_unique<output_capture>(stderr, 2, port >= 0, [this](const string& text) { output("stderr", text); });
		std::thread([this] { run(); }).detach();
		std::unique_lock<std::mutex> l(mutex);
		changed.wait(l, [&] { return start_requested; });
		if (terminating) return false;
		if (!script.empty()) return true;
		script = get<string>(start_arguments, "program", "");
		if (script.empty()) {
			l.unlock();
			fail_start("No script was given. Set program to the path of the script.");
			return false;
		}
		args.assign(1, script);
		Array::Ptr list = get_array(start_arguments, "args");
		for (size_t i = 0; list && i < list->size(); i++) args.push_back(list->get(i).convert<string>());
		return true;
	}
	void fail_start(const string& text) {
		sync_output();
		std::unique_lock<std::mutex> l(mutex);
		Object::Ptr start = std::exchange(start_request, nullptr);
		l.unlock();
		if (start) respond_error(start, text);
	}
	bool configure() {
		std::unique_lock<std::mutex> l(mutex);
		if (terminating) return false;
		compiled = true;
		if (!connected) return true;
		l.unlock();
		send_event("initialized");
		l.lock();
		while (!start_allowed) {
			if (!queue.empty()) handle_queued(l);
			else changed.wait(l);
		}
		return !terminating;
	}
	void main_begin() {
		std::lock_guard<std::mutex> l(mutex);
		if (session && get(start_arguments, "stopOnEntry", false)) {
			step_thread = 1;
			step = STEP_ENTRY;
		}
	}
	void main_end() {
		std::unique_lock<std::mutex> l(mutex);
		wait_until(l, [&] { return !stopped; });
	}
	void end(int retcode) {
		{
			std::unique_lock<std::mutex> l(mutex);
			if (ending.exchange(true)) return;
			session = false;
		}
		clear_breakpoints();
		sync_output();
		send_event("exited", object({{"exitCode", retcode}}));
		send_event("terminated");
		std::unique_lock<std::mutex> l(mutex);
		changed.wait_for(l, std::chrono::seconds(1), [&] { return !connected; }); // So that the editor receives the response to its last request.
		ended = true;
		changed.notify_all();
	}
	void clear_breakpoints() {
		std::lock_guard<std::recursive_mutex> l(breakpoints_mutex);
		if (ending) breakpoints.clear();
		else breakpoints.remove_if([](const breakpoint& b) { return !b.from_script; });
		index_breakpoints();
	}

	// Waiting

	static bool pump() { // The window would otherwise stop responding, and a keyboard hook would slow down typing in all programs.
		if (!thread_is_main() || !SDL_WasInit(SDL_INIT_VIDEO)) return false;
		SDL_PumpEvents();
		return true;
	}
	template <class F> void wait_until(std::unique_lock<std::mutex>& l, F&& condition) {
		while (!condition()) {
			l.unlock();
			const bool pumped = pump();
			l.lock();
			if (condition()) return;
			if (pumped) changed.wait_for(l, std::chrono::milliseconds(15));
			else if (thread_is_main()) changed.wait_for(l, std::chrono::milliseconds(200));
			else changed.wait(l);
		}
	}
	void handle_queued(std::unique_lock<std::mutex>& l) {
		Object::Ptr request = queue.front();
		queue.pop_front();
		has_queue = !queue.empty();
		changed.notify_all();
		l.unlock();
		try {
			handle_paused(request);
		} catch (debug_error& e) {
			respond_error(request, e.text);
		} catch (Poco::Exception& e) {
			respond_error(request, ::exception_text(e));
		} catch (std::exception& e) {
			respond_error(request, e.what());
		}
		l.lock();
	}
	void park(std::unique_lock<std::mutex>& l, asIScriptContext* ctx) { // Another thread has paused the script.
		threads[g_thread_state.id].paused = ctx;
		wait_until(l, [&] { return !stopped; });
		threads[g_thread_state.id].paused = nullptr;
	}
	void pause(asIScriptContext* ctx, const string& reason, const string& description, const string& text = "", const std::vector<int>& hit = {}) {
		register_thread();
		std::unique_lock<std::mutex> l(mutex);
		while (stopped) park(l, ctx);
		if (!session || ending || terminating) return;
		stopped = stopped_hint = true;
		resume_requested = false;
		pausing = false;
		step = NO_STEP;
		abort_evaluation = false;
		threads[g_thread_state.id].paused = ctx;
		l.unlock();
		sync_output();
		Object::Ptr body = object({{"reason", reason}, {"description", description}, {"threadId", g_thread_state.id}, {"allThreadsStopped", true}});
		if (!text.empty()) body->set("text", valid_utf8(text));
		if (!hit.empty()) {
			Array::Ptr ids = new Array;
			for (int id : hit) ids->add(id);
			body->set("hitBreakpointIds", ids);
		}
		send_event("stopped", body);
		l.lock();
		while (!resume_requested) {
			wait_until(l, [&] { return resume_requested || !queue.empty(); });
			if (!resume_requested) handle_queued(l);
		}
		l.unlock();
		frames.clear();
		containers.clear();
		release_held();
		l.lock();
		while (!queue.empty()) {
			if (get<string>(queue.front(), "command", "").ends_with("Breakpoints")) {
				handle_queued(l); // Breakpoints can be set at any time.
				continue;
			}
			Object::Ptr request = queue.front();
			queue.pop_front();
			l.unlock();
			respond_error(request, "The script is not paused any more", "notStopped");
			l.lock();
		}
		has_queue = false;
		threads[g_thread_state.id].paused = nullptr;
		stopped = stopped_hint = false;
		changed.notify_all();
	}
	void register_thread() {
		if (g_thread_state.id) return;
		{
			std::lock_guard<std::mutex> l(mutex);
			g_thread_state.id = thread_is_main() ? 1 : next_thread++;
			string name;
			if (Poco::Thread* thread = Poco::Thread::current()) name = thread->getName();
			if (name.empty() || name[0] == '#') name = "Thread " + std::to_string(g_thread_state.id); // Poco names a thread after its number if the script doesn't.
			threads[g_thread_state.id].name = valid_utf8(name);
		}
		if (session) send_event("thread", object({{"reason", string("started")}, {"threadId", g_thread_state.id}}));
	}
	void thread_end() {
		if (!g_thread_state.id || g_thread_state.id == 1) return;
		const int id = std::exchange(g_thread_state.id, 0);
		{
			std::lock_guard<std::mutex> l(mutex);
			threads.erase(id);
		}
		if (session) send_event("thread", object({{"reason", string("exited")}, {"threadId", id}}));
	}

	// Called while the script runs

	void LineCallback(asIScriptContext* ctx) override {
		if (g_thread_state.evaluating) {
			if (abort_evaluation || g_thread_state.has_deadline && steady::now() > g_thread_state.deadline) ctx->Abort();
			return;
		}
		if (terminating && thread_is_main() && !ending) return end_program();
		if (!session || ctx->GetState() != asEXECUTION_ACTIVE) return;
		if (!g_thread_state.id) register_thread();
		if (stopped_hint) {
			std::unique_lock<std::mutex> l(mutex);
			if (stopped) park(l, ctx);
			l.unlock();
			if (terminating && thread_is_main()) return end_program();
			if (!session) return;
		}
		if (has_queue) {
			std::unique_lock<std::mutex> l(mutex);
			while (!queue.empty() && !stopped) handle_queued(l);
		}
		if (resolve_pending.exchange(false)) resolve_breakpoints(true);
		std::vector<int> hit;
		if (has_breakpoints && check_breakpoints(ctx, hit)) pause(ctx, "breakpoint", "Paused at a breakpoint", "", hit);
		else if (step != NO_STEP && step_finished(ctx)) {
			if (step == STEP_ENTRY) pause(ctx, "entry", "Paused at the start of the script");
			else pause(ctx, "step", "Paused after a step");
		} else if (pausing && pause_here()) pause(ctx, "pause", "Paused");
		if (terminating && thread_is_main()) end_program();
	}
	void end_program() {
		terminating = false;
		Exit(0);
	}
	bool step_finished(asIScriptContext* ctx) {
		switch (step) {
			case STEP_IN: case STEP_ENTRY: return g_thread_state.id == step_thread;
			case STEP_NEXT: return ctx == step_context && ctx->GetCallstackSize() <= step_depth;
			case STEP_RETURN: return ctx == step_context && ctx->GetCallstackSize() < step_depth;
			default: return false;
		}
	}
	bool pause_here() { // The selected thread may be waiting for something, in which case any other is paused.
		std::lock_guard<std::mutex> l(mutex);
		return pausing && (pause_thread == g_thread_state.id || steady::now() - pause_time > std::chrono::milliseconds(200));
	}
	void TakeCommands(asIScriptContext* ctx) override { // debug_break()
		if (ctx && !g_thread_state.evaluating && session) pause(ctx, "breakpoint", "Paused by debug_break");
	}
	void Output(const string& text) override { output("console", text); }
	void exception(asIScriptContext* ctx) {
		if (g_thread_state.evaluating || !session || g_shutting_down) return;
		const bool caught = ctx->WillExceptionBeCaught();
		if (!break_all_exceptions && (caught || !break_uncaught_exceptions)) return;
		{
			std::lock_guard<std::mutex> l(mutex);
			exception_text = ctx->GetExceptionString();
			exception_caught = caught;
		}
		pause(ctx, "exception", caught ? "Paused on an exception" : "Paused on an uncaught exception", ctx->GetExceptionString());
	}

	// Breakpoints

	static string path_key(const string& path) {
		string key = Poco::Path(path).makeAbsolute().toString(Poco::Path::PATH_UNIX);
		#ifdef _WIN32
		key = Poco::UTF8::toLower(key);
		#endif
		return key;
	}
	const section_info& section(const char* name) { // Requires breakpoints_mutex.
		auto it = sections.find(name);
		if (it != sections.end()) return it->second;
		section_info info;
		info.name = info.key = name;
		try {
			Poco::Path path(name);
			path.makeAbsolute(Poco::Path(start_directory));
			if (*name && Poco::File(path).exists()) {
				info.path = path.toString();
				info.name = path.getFileName();
				info.key = path_key(info.path);
			}
		} catch (Poco::Exception&) {}
		return sections[name] = info;
	}
	static bool same_file(const breakpoint& b, const section_info& s) {
		if (!b.name_only) return b.key == s.key;
		return s.path.empty() ? b.key == s.key : Poco::UTF8::icompare(b.key, s.name) == 0;
	}
	static bool function_matches(const breakpoint& b, asIScriptFunction* func) {
		const string scope = func->GetObjectName() ? func->GetObjectName() : func->GetNamespace() ? func->GetNamespace() : "";
		return b.name == func->GetName() || b.name == scope + "::" + func->GetName();
	}
	template <class F> void each_function(F&& callback) {
		for (int id = 1, last = GetEngine()->GetLastFunctionId(); id <= last; id++) {
			asIScriptFunction* func = GetEngine()->GetFunctionById(id);
			if (func && func->GetFuncType() == asFUNC_SCRIPT && func->GetLineEntryCount() > 0) callback(func);
		}
	}
	// Finds the lines with code at which the breakpoints apply.
	void resolve_breakpoints(bool notify) {
		std::lock_guard<std::recursive_mutex> l(breakpoints_mutex);
		struct place { int line = 0; int distance = INT_MAX; };
		std::unordered_map<breakpoint*, place> places;
		each_function([&](asIScriptFunction* func) {
			std::map<const char*, std::set<int>> lines;
			const char* name;
			int row, first_row = 0;
			for (int i = 0; i < func->GetLineEntryCount(); i++) {
				if (func->GetLineEntry(i, &row, nullptr, &name, nullptr) < 0 || !name || row < 1) continue;
				if (!first_row) first_row = row;
				lines[name].insert(row);
			}
			const char* declared_section = nullptr;
			int declared_row = 0;
			func->GetDeclaredAt(&declared_section, &declared_row, nullptr);
			for (breakpoint& b : breakpoints) {
				if (b.function) {
					if (first_row && function_matches(b, func)) places[&b].line = first_row;
					continue;
				}
				for (const auto& s : lines) {
					if (!same_file(b, section(s.first))) continue;
					auto next = s.second.lower_bound(b.requested);
					if (next == s.second.end()) continue;
					// A line within the function takes priority over the beginning of another one that follows.
					int begin = *s.second.begin();
					if (declared_section == s.first && declared_row > 0) begin = std::min(begin, declared_row);
					const int distance = begin <= b.requested ? *next - b.requested : 1000000 + begin - b.requested;
					place& p = places[&b];
					if (distance < p.distance) p = {*next, distance};
				}
			}
		});
		for (breakpoint& b : breakpoints) {
			auto found = places.find(&b);
			const bool verified = found != places.end() && found->second.line > 0;
			const int line = verified ? found->second.line : b.requested;
			const bool changed = verified != b.verified || line != b.line;
			b.verified = verified;
			b.line = line;
			if (notify && changed && !b.from_script) send_event("breakpoint", object({{"reason", string("changed")}, {"breakpoint", describe(b)}}));
		}
		index_breakpoints();
	}
	void index_breakpoints() {
		breakpoint_lines.clear();
		for (breakpoint& b : breakpoints) {
			if (b.function) continue;
			breakpoint_lines[b.line].push_back(&b);
			if (b.requested != b.line) breakpoint_lines[b.requested].push_back(&b); // Code that was removed after it ran, such as the initial value of a global variable.
		}
		for (breakpoint& b : breakpoints) {
			if (!b.function || !b.verified) continue;
			each_function([&](asIScriptFunction* func) { // Several functions can have the name.
				int row = 0;
				func->GetLineEntry(0, &row, nullptr, nullptr, nullptr);
				if (!function_matches(b, func)) return;
				auto& list = breakpoint_lines[row];
				if (std::find(list.begin(), list.end(), &b) == list.end()) list.push_back(&b);
			});
		}
		has_breakpoints = !breakpoint_lines.empty();
	}
	Object::Ptr describe(const breakpoint& b) {
		Object::Ptr o = object({{"id", b.id}, {"verified", b.verified}});
		if (!b.function) o->set("line", b.line - (lines_from_1 ? 0 : 1));
		if (!b.path.empty()) o->set("source", object({{"name", Poco::Path(b.path).getFileName()}, {"path", b.path}}));
		if (!b.verified) o->set("message", string(b.function ? "No function of the script has this name yet" : "The script has no code here yet"));
		return o;
	}
	void set_breakpoints(const Object::Ptr& request, bool resolve) {
		const bool functions = get<string>(request, "command", "") == "setFunctionBreakpoints";
		const Object::Ptr arguments = get_object(request, "arguments"), source = get_object(arguments, "source");
		const string path = get<string>(source, "path", ""), name = get<string>(source, "name", "");
		if (!functions && path.empty() && name.empty()) throw debug_error{"The source has no path"};
		const string key = functions ? "" : path.empty() ? name : path_key(path);
		Array::Ptr list = get_array(arguments, "breakpoints"), result = new Array;
		std::lock_guard<std::recursive_mutex> l(breakpoints_mutex);
		breakpoints.remove_if([&](const breakpoint& b) { return !b.from_script && b.function == functions && (functions || b.key == key); });
		std::vector<breakpoint*> added;
		for (size_t i = 0; list && i < list->size(); i++) {
			const Object::Ptr item = list->getObject(i);
			breakpoint b;
			b.id = next_breakpoint++;
			b.function = functions;
			b.key = key;
			b.path = path;
			b.name = Poco::trim(get<string>(item, "name", ""));
			b.requested = b.line = functions ? 0 : get(item, "line", 0) + (lines_from_1 ? 0 : 1);
			b.condition = Poco::trim(get<string>(item, "condition", ""));
			b.hit_condition = Poco::trim(get<string>(item, "hitCondition", ""));
			b.log = get<string>(item, "logMessage", "");
			breakpoints.push_back(b);
			added.push_back(&breakpoints.back());
		}
		if (resolve) resolve_breakpoints(false);
		else {
			index_breakpoints_without_functions();
			resolve_pending = true;
		}
		for (breakpoint* b : added) result->add(describe(*b));
		respond(request, object({{"breakpoints", result}}));
	}
	void index_breakpoints_without_functions() {
		breakpoint_lines.clear();
		for (breakpoint& b : breakpoints) if (!b.function) breakpoint_lines[b.line].push_back(&b);
		has_breakpoints = !breakpoint_lines.empty();
	}
	void add_script_breakpoint(breakpoint b) {
		std::lock_guard<std::recursive_mutex> l(breakpoints_mutex);
		b.id = next_breakpoint++;
		b.from_script = true;
		breakpoints.push_back(b);
		resolve_breakpoints(false);
	}
	void AddFileBreakPoint(const string& file, int line) override {
		breakpoint b;
		b.key = Poco::trim(file);
		size_t slash = b.key.find_last_of("\\/");
		if (slash != string::npos) b.key.erase(0, slash + 1);
		b.name_only = true;
		b.requested = b.line = line;
		add_script_breakpoint(b);
	}
	void AddFuncBreakPoint(const string& name) override {
		breakpoint b;
		b.name = Poco::trim(name);
		b.function = true;
		add_script_breakpoint(b);
	}
	static bool hit_condition_met(const string& condition, int hits) {
		size_t digits = condition.find_first_of("0123456789");
		if (digits == string::npos) return true;
		const string op = Poco::trim(condition.substr(0, digits));
		const int count = std::atoi(condition.c_str() + digits);
		if (op == ">") return hits > count;
		if (op == "<") return hits < count;
		if (op == "<=") return hits <= count;
		if (op == "=" || op == "==") return hits == count;
		if (op == "%") return count > 0 && hits % count == 0;
		return hits >= count;
	}
	bool check_breakpoints(asIScriptContext* ctx, std::vector<int>& hit) {
		const char* name = nullptr;
		int column = 0;
		const int line = ctx->GetLineNumber(0, &column, &name);
		struct candidate { int id; string condition, hit_condition, log; std::shared_ptr<compiled_code> compiled; };
		std::vector<candidate> candidates;
		asIScriptFunction* func = ctx->GetFunction();
		if (!name || !func) return false;
		{
			std::lock_guard<std::recursive_mutex> l(breakpoints_mutex);
			auto it = breakpoint_lines.find(line);
			if (it == breakpoint_lines.end()) return false;
			// A line can contain several statements, only the first counts.
			int first_line = 0, first_column = -1;
			for (int i = 0; i < func->GetLineEntryCount(); i++) {
				int row = 0, col = 0;
				const char* s = nullptr;
				if (func->GetLineEntry(i, &row, &col, &s, nullptr) < 0) continue;
				if (i == 0) first_line = row;
				if (row != line || s != name) continue;
				first_column = col;
				break;
			}
			if (first_column >= 0 && first_column != column) return false;
			const section_info& s = section(name);
			for (breakpoint* b : it->second) {
				if (b->function ? line == first_line && function_matches(*b, func) : same_file(*b, s)) candidates.push_back({b->id, b->condition, b->hit_condition, b->log, b->compiled_condition});
			}
		}
		// The conditions are evaluated without the lock, as they can take long.
		for (candidate& c : candidates) {
			if (!c.condition.empty()) {
				bool met = true;
				try {
					const auto before = c.compiled;
					script_value result = evaluate_code({ctx, 0}, c.condition, c.compiled, 2000);
					if (result.type_id != asTYPEID_BOOL) throw debug_error{"it is not true or false"};
					met = *(bool*)result.ptr;
					if (c.compiled != before) {
						std::lock_guard<std::recursive_mutex> l(breakpoints_mutex);
						for (breakpoint& b : breakpoints) if (b.id == c.id) b.compiled_condition = c.compiled;
					}
				} catch (debug_error& e) {
					output("console", "The condition " + c.condition + " of a breakpoint can't be used: " + e.text + "\n");
				}
				release_held();
				if (!met) continue;
			}
			if (!c.hit_condition.empty()) {
				int hits = 0;
				std::lock_guard<std::recursive_mutex> l(breakpoints_mutex);
				for (breakpoint& b : breakpoints) if (b.id == c.id) hits = ++b.hits;
				if (!hit_condition_met(c.hit_condition, hits)) continue;
			}
			if (!c.log.empty()) {
				const string text = expand_log({ctx, 0}, c.log);
				sync_output();
				output("console", text + "\n");
				release_held();
				continue;
			}
			hit.push_back(c.id);
		}
		return !hit.empty();
	}
	string expand_log(const frame_info& frame, const string& log) {
		string text;
		for (size_t i = 0; i < log.size(); i++) {
			size_t end = log[i] == '{' ? log.find('}', i) : string::npos;
			if (end == string::npos) {
				text += log[i];
				continue;
			}
			try {
				script_value v = evaluate(frame, log.substr(i + 1, end - i - 1), 2000);
				if (is_string(v)) text += *(string*)v.ptr;
				else text += describe_value(v);
			} catch (debug_error& e) {
				text += "(" + e.text + ")";
			}
			i = end;
		}
		return text;
	}

	// Values

	// Turns a handle into the object it refers to, which can be null.
	script_value dereference(script_value v) {
		if (!v.ptr || !(v.type_id & asTYPEID_OBJHANDLE)) return v;
		v.ptr = *(void**)v.ptr;
		v.type_id &= ~(asTYPEID_OBJHANDLE | asTYPEID_HANDLETOCONST);
		return actual_type(v);
	}
	script_value actual_type(script_value v) { // The object can belong to a class derived from the one that a handle is declared with.
		if (v.ptr && (v.type_id & asTYPEID_SCRIPTOBJECT)) v.type_id = ((asIScriptObject*)v.ptr)->GetTypeId();
		return v;
	}
	bool is_string(const script_value& v) { return v.ptr && v.type_id == GetEngine()->GetStringFactory(); }
	static bool is_type(asITypeInfo* type, const char* name) { return type && !strcmp(type->GetName(), name) && !*type->GetNamespace(); }
	string type_name(int type_id) {
		const char* name = GetEngine()->GetTypeDeclaration(type_id);
		return name ? name : "";
	}
	static string quote(const string& s, size_t limit) {
		string result = "\"";
		for (size_t i = 0; i < s.size(); i++) {
			if (i >= limit && (s[i] & 0xc0) != 0x80) return result + "\" and " + std::to_string(s.size() - i) + " more bytes";
			switch (s[i]) {
				case '\n': result += "\\n"; break;
				case '\r': result += "\\r"; break;
				case '\t': result += "\\t"; break;
				case '\0': result += "\\0"; break;
				case '"': result += "\\\""; break;
				case '\\': result += "\\\\"; break;
				default: result += s[i];
			}
		}
		return result + "\"";
	}
	// A short text which makes sense when a screen reader speaks it, so without addresses.
	string describe_value(script_value v, size_t string_limit = 1000, int depth = 1) {
		if (v.type_id == asTYPEID_VOID) return "";
		if (!v.ptr) return "not initialized";
		if (v.type_id & asTYPEID_OBJHANDLE) {
			v = dereference(v);
			if (!v.ptr) return "null";
		}
		if (v.type_id == asTYPEID_FLOAT || v.type_id == asTYPEID_DOUBLE) {
			char text[64];
			auto end = v.type_id == asTYPEID_FLOAT ? std::to_chars(text, text + sizeof(text), *(float*)v.ptr) : std::to_chars(text, text + sizeof(text), *(double*)v.ptr);
			return string(text, end.ptr);
		}
		if (!(v.type_id & asTYPEID_MASK_OBJECT)) return ToString(v.ptr, v.type_id, 0, GetEngine());
		if (is_string(v)) return quote(*(string*)v.ptr, string_limit);
		asITypeInfo* type = GetEngine()->GetTypeInfoById(v.type_id);
		if (!type) return "";
		if (type->GetFlags() & asOBJ_FUNCDEF) return ((asIScriptFunction*)v.ptr)->GetDeclaration();
		if (is_type(type, "array")) {
			CScriptArray* array = (CScriptArray*)v.ptr;
			string text = array->GetSize() == 1 ? "1 element" : std::to_string(array->GetSize()) + " elements";
			if (depth < 1) return text;
			for (uint32_t i = 0; i < array->GetSize(); i++) {
				text += i ? ", " : ": ";
				if (i == 10 || text.size() > 200) return text + "...";
				text += describe_value({array->At(i), array->GetElementTypeId()}, 40, depth - 1);
			}
			return text;
		}
		if (is_type(type, "dictionary")) {
			const uint32_t size = ((CScriptDictionary*)v.ptr)->GetSize();
			return size == 1 ? "1 key" : std::to_string(size) + " keys";
		}
		if (!(v.type_id & asTYPEID_SCRIPTOBJECT) && m_toStringCallbacks.count(type)) return m_toStringCallbacks[type](v.ptr, 0, this);
		return type_name(v.type_id);
	}
	script_value registered_property(asITypeInfo* type, uint32_t index, void* object, const char** name) {
		int type_id = 0, offset = 0, composite_offset = 0;
		bool reference = false, indirect = false;
		type->GetProperty(index, name, &type_id, nullptr, nullptr, &offset, &reference, nullptr, &composite_offset, &indirect);
		uint8_t* ptr = (uint8_t*)object + composite_offset;
		if (indirect) ptr = *(uint8_t**)ptr;
		if (!ptr) return {nullptr, type_id};
		ptr += offset;
		if (reference) ptr = *(uint8_t**)ptr;
		return {ptr, type_id};
	}
	uint32_t child_count(const script_value& object) {
		if (!object.ptr || !(object.type_id & asTYPEID_MASK_OBJECT)) return 0;
		asITypeInfo* type = GetEngine()->GetTypeInfoById(object.type_id);
		if (!type || type->GetFlags() & asOBJ_FUNCDEF || is_string(object)) return 0;
		if (is_type(type, "array")) return ((CScriptArray*)object.ptr)->GetSize();
		if (is_type(type, "dictionary")) return ((CScriptDictionary*)object.ptr)->GetSize();
		if (object.type_id & asTYPEID_SCRIPTOBJECT) return ((asIScriptObject*)object.ptr)->GetPropertyCount();
		return type->GetPropertyCount();
	}
	std::vector<named_value> children(const script_value& object, const string& expression, uint32_t start = 0, uint32_t count = 0) {
		std::vector<named_value> result;
		const uint32_t size = child_count(object), end = count && count < size - std::min(start, size) ? start + count : size;
		asITypeInfo* type = GetEngine()->GetTypeInfoById(object.type_id);
		CScriptArray* array = is_type(type, "array") ? (CScriptArray*)object.ptr : nullptr;
		if (is_type(type, "dictionary")) {
			CScriptDictionary* dictionary = (CScriptDictionary*)object.ptr;
			uint32_t i = 0;
			for (auto it = dictionary->begin(); it != dictionary->end(); ++it, i++) {
				const string key = it.GetKey();
				const bool simple = !expression.empty() && key.find_first_of("\"\\\r\n") == string::npos;
				if (i >= start && i < end) result.push_back({key, simple ? expression + "[\"" + key + "\"]" : "", {(void*)it.GetAddressOfValue(), it.GetTypeId()}});
			}
			return result;
		}
		for (uint32_t i = start; i < end; i++) {
			if (array) {
				const string index = "[" + std::to_string(i) + "]";
				result.push_back({index, expression.empty() ? "" : expression + index, {array->At(i), array->GetElementTypeId()}});
				continue;
			}
			const char* name = nullptr;
			script_value v;
			if (object.type_id & asTYPEID_SCRIPTOBJECT) {
				asIScriptObject* o = (asIScriptObject*)object.ptr;
				name = o->GetPropertyName(i);
				v = {o->GetAddressOfProperty(i), o->GetPropertyTypeId(i)};
			} else v = registered_property(type, i, object.ptr, &name);
			if (name) result.push_back({name, expression.empty() ? "" : expression + "." + name, v});
		}
		return result;
	}
	void hold(void* ptr, asITypeInfo* type) {
		if (!ptr) return;
		type->AddRef();
		held.push_back({ptr, type});
	}
	bool hold_reference(const script_value& object) { // Returns false for objects that can't be kept alive.
		asITypeInfo* type = GetEngine()->GetTypeInfoById(object.type_id);
		if (!type || !(type->GetFlags() & asOBJ_REF) || type->GetFlags() & (asOBJ_NOCOUNT | asOBJ_SCOPED | asOBJ_NOHANDLE)) return false;
		GetEngine()->AddRefScriptObject(object.ptr, type);
		hold(object.ptr, type);
		return true;
	}
	void release_held() {
		const bool evaluating = std::exchange(g_thread_state.evaluating, true); // Destructors of script classes shouldn't pause again.
		const bool deadline = std::exchange(g_thread_state.has_deadline, false);
		for (const held_object& h : std::exchange(held, {})) {
			GetEngine()->ReleaseScriptObject(h.ptr, h.type);
			h.type->Release();
		}
		storage.clear();
		g_thread_state.evaluating = evaluating;
		g_thread_state.has_deadline = deadline;
	}

	// Expressions

	struct token { asETokenClass kind; string text; size_t pos; };
	std::vector<token> tokenize(const string& code) {
		std::vector<token> result;
		for (size_t pos = 0; pos < code.size();) {
			uint32_t length = 0;
			asETokenClass kind = GetEngine()->ParseToken(code.c_str() + pos, code.size() - pos, &length);
			if (!length) length = 1;
			if (kind != asTC_WHITESPACE && kind != asTC_COMMENT) result.push_back({kind, code.substr(pos, length), pos});
			pos += length;
		}
		return result;
	}
	// Returns whether the variable exists, even if it has no value yet.
	bool find_local(const frame_info& frame, const string& name, script_value& value) {
		asIScriptFunction* func = frame.ctx->GetFunction(frame.level);
		for (uint32_t i = func ? func->GetVarCount() : 0; i-- > 0;) { // From the end, as an inner block can reuse a name.
			const char* variable = nullptr;
			asETypeModifiers modifiers = asTM_NONE;
			if (frame.ctx->GetVar(i, frame.level, &variable, &value.type_id, &modifiers) < 0 || !variable || name != variable || !frame.ctx->IsVarInScope(i, frame.level)) continue;
			value.ptr = frame.ctx->GetAddressOfVar(i, frame.level);
			value.is_const = modifiers & asTM_CONST;
			return true;
		}
		return false;
	}
	script_value this_object(const frame_info& frame) { return {frame.ctx->GetThisPointer(frame.level), frame.ctx->GetThisTypeId(frame.level)}; }
	bool find_member(const script_value& object, const string& name, script_value& value) {
		asITypeInfo* type = object.ptr ? GetEngine()->GetTypeInfoById(object.type_id) : nullptr;
		if (is_type(type, "dictionary") || is_type(type, "array") || is_string(object)) return false;
		for (const named_value& child : children(object, "")) {
			if (child.name != name) continue;
			value = child.value;
			return true;
		}
		return false;
	}
	bool find_global(const frame_info& frame, const string& scope, bool absolute, const string& name, script_value& value) {
		asIScriptFunction* func = frame.ctx->GetFunction(frame.level);
		asIScriptModule* mod = func ? func->GetModule() : nullptr;
		if (!mod) return false;
		string current = absolute || !func->GetNamespace() ? "" : func->GetNamespace();
		for (;;) { // From the namespace of the function outwards.
			const string wanted = current.empty() ? scope : scope.empty() ? current : current + "::" + scope;
			for (uint32_t i = 0; i < mod->GetGlobalVarCount(); i++) {
				const char* variable = nullptr, * space = nullptr;
				mod->GetGlobalVar(i, &variable, &space, &value.type_id, &value.is_const);
				if (name != variable || wanted != space) continue;
				value.ptr = mod->GetAddressOfGlobalVar(i);
				return true;
			}
			if (current.empty()) return false;
			size_t parent = current.rfind("::");
			current.erase(parent == string::npos ? 0 : parent);
		}
	}
	// Follows names, members and constant indexes without executing anything. Returns false if the expression contains something else or if there is no such variable.
	bool find_value(const frame_info& frame, const string& expression, script_value& value) {
		std::vector<token> tokens = tokenize(expression);
		size_t i = 0;
		string scope, name;
		bool absolute = false;
		if (i < tokens.size() && tokens[i].text == "::") {
			absolute = true;
			i++;
		}
		for (;; i += 2) {
			if (i >= tokens.size() || tokens[i].kind != asTC_IDENTIFIER) return false;
			name = tokens[i].text;
			if (i + 1 >= tokens.size() || tokens[i + 1].text != "::") break;
			scope += (scope.empty() ? "" : "::") + name;
		}
		i++;
		bool found = false;
		if (scope.empty() && !absolute) {
			found = find_local(frame, name, value);
			if (!found) {
				const script_value self = this_object(frame);
				if (name == "this") {
					value = self;
					found = self.ptr;
				} else found = find_member(self, name, value);
			}
		}
		if (!found && !find_global(frame, scope, absolute, name, value)) return false;
		while (i < tokens.size()) {
			const script_value object = dereference(value);
			if (!object.ptr) return false;
			value = script_value();
			if (tokens[i].text == "." && i + 1 < tokens.size()) {
				if (!find_member(object, tokens[i + 1].text, value)) return false;
				i += 2;
			} else if (tokens[i].text == "[" && i + 2 < tokens.size() && tokens[i + 2].text == "]") {
				asITypeInfo* type = GetEngine()->GetTypeInfoById(object.type_id);
				const string& index = tokens[i + 1].text;
				if (tokens[i + 1].kind != asTC_VALUE) return false;
				if (is_type(type, "array")) {
					uint32_t n = 0;
					auto parsed = std::from_chars(index.data(), index.data() + index.size(), n);
					if (parsed.ec != std::errc() || parsed.ptr != index.data() + index.size() || n >= child_count(object)) return false;
					value = children(object, "", n, 1)[0].value;
				} else if (is_type(type, "dictionary")) {
					if (index.size() < 2 || index[0] != '"' || index.find('\\') != string::npos) return false;
					for (const named_value& child : children(object, "")) if (child.name == index.substr(1, index.size() - 2)) value = child.value;
					if (!value.ptr) return false;
				} else return false;
				i += 3;
			} else return false;
		}
		return true;
	}
	struct message_collector { string first; };
	static void collect_message(const asSMessageInfo* message, void* collector) {
		message_collector* c = (message_collector*)collector;
		if (message->type == asMSGTYPE_ERROR && c->first.empty()) c->first = message->message;
	}
	string parameter_declaration(const script_value& v, const string& name) {
		string type = GetEngine()->GetTypeDeclaration(v.type_id, true);
		if (v.is_const && !type.starts_with("const ")) type = v.type_id & asTYPEID_OBJHANDLE ? type + " const" : "const " + type;
		return type + " &inout " + name;
	}
	script_value parameter_value(const frame_info& frame, const code_parameter& p, const script_value& target) {
		script_value v;
		if (p.kind == code_parameter::TARGET) return target;
		if (p.kind == code_parameter::THIS_OBJECT) return this_object(frame);
		if (p.kind == code_parameter::LOCAL) find_local(frame, p.name, v);
		else find_member(this_object(frame), p.name, v);
		return v;
	}
	// The code can't be compiled as a part of the paused function, so what it uses from there is passed to it by reference.
	std::shared_ptr<compiled_code> compile(const frame_info& frame, const string& code, const script_value& target = script_value()) {
		asIScriptFunction* func = frame.ctx->GetFunction(frame.level);
		asIScriptModule* mod = func ? func->GetModule() : nullptr;
		if (!mod) throw debug_error{"This function has no module"};
		auto result = std::make_shared<compiled_code>();
		result->text = code;
		result->in_function = func->GetId();
		const script_value self = this_object(frame);
		asITypeInfo* self_type = self.ptr ? GetEngine()->GetTypeInfoById(self.type_id) : nullptr;
		string parameters, expression;
		auto add = [&](decltype(code_parameter::kind) kind, const string& name, const script_value& v) {
			for (const code_parameter& p : result->parameters) if (p.kind == kind && p.name == name) return;
			result->parameters.push_back({kind, name});
			parameters += (parameters.empty() ? "" : ", ") + parameter_declaration(v, name);
		};
		if (target.ptr) add(code_parameter::TARGET, "nvgt_debug_target", target);
		const std::vector<token> tokens = tokenize(code);
		size_t copied = 0;
		for (size_t i = 0; i < tokens.size(); i++) {
			const token& t = tokens[i];
			if (t.kind != asTC_IDENTIFIER && t.text != "this") continue;
			const string before = i ? tokens[i - 1].text : "", after = i + 1 < tokens.size() ? tokens[i + 1].text : "";
			if (before == "." || before == "::" || after == "::") continue;
			script_value v;
			if (t.text == "this" && self_type) {
				add(code_parameter::THIS_OBJECT, "nvgt_debug_this", self);
				expression += code.substr(copied, t.pos - copied) + "nvgt_debug_this";
				copied = t.pos + t.text.size();
			} else if (find_local(frame, t.text, v)) {
				if (!v.ptr) throw debug_error{t.text + " is not initialized yet"};
				add(code_parameter::LOCAL, t.text, v);
			} else if (self_type && find_member(self, t.text, v)) {
				if (!v.ptr) throw debug_error{t.text + " is not initialized yet"};
				add(code_parameter::THIS_MEMBER, t.text, v);
			} else if (self_type && (self_type->GetMethodByName(t.text.c_str()) || method_exists(self_type, t.text) || method_exists(self_type, "get_" + t.text) || method_exists(self_type, "set_" + t.text))) {
				add(code_parameter::THIS_OBJECT, "nvgt_debug_this", self);
				expression += code.substr(copied, t.pos - copied) + "nvgt_debug_this." + t.text;
				copied = t.pos + t.text.size();
			}
		}
		expression += code.substr(copied);
		std::vector<string> attempts;
		if (target.ptr) attempts = {string(target.type_id & asTYPEID_OBJHANDLE ? "@" : "") + "nvgt_debug_target = (" + expression + "\n);"};
		else {
			if (code.find(';') == string::npos) attempts = {"nvgt_debug_result(@(" + expression + "\n));", "nvgt_debug_result((" + expression + "\n));"}; // The first keeps the identity of objects, but only works for those with handles.
			attempts.push_back(expression + "\n;");
		}
		asSFuncPtr callback;
		void* callback_object = nullptr;
		asDWORD convention = 0;
		const bool had_callback = GetEngine()->GetMessageCallback(&callback, &callback_object, &convention) >= 0;
		const string space = mod->GetDefaultNamespace();
		mod->SetDefaultNamespace(func->GetNamespace() ? func->GetNamespace() : "");
		message_collector messages;
		for (const string& attempt : attempts) {
			messages.first.clear();
			GetEngine()->SetMessageCallback(asFUNCTION(collect_message), &messages, asCALL_CDECL);
			const int r = mod->CompileFunction("debugger", ("void nvgt_debug_code(" + parameters + ") { " + attempt + " }").c_str(), 0, 0, &result->func);
			if (r >= 0) break;
			if (r == asBUILD_IN_PROGRESS) messages.first = "The script is compiling other code at the moment";
		}
		mod->SetDefaultNamespace(space.c_str());
		if (had_callback) GetEngine()->SetMessageCallback(callback, callback_object, convention);
		else GetEngine()->ClearMessageCallback();
		if (!result->func) throw debug_error{messages.first.empty() ? "This expression can't be compiled" : messages.first};
		return result;
	}
	static bool method_exists(asITypeInfo* type, const string& name) {
		for (uint32_t i = 0; i < type->GetMethodCount(); i++) if (name == type->GetMethodByIndex(i)->GetName()) return true;
		return false;
	}
	script_value execute(const frame_info& frame, const compiled_code& code, int timeout, const script_value& target = script_value()) {
		asIScriptContext* ctx = GetEngine()->RequestContext();
		if (!ctx) throw debug_error{"No context is available"};
		const thread_state outer = g_thread_state;
		g_thread_state.evaluating = true;
		g_thread_state.has_deadline = timeout > 0;
		g_thread_state.deadline = steady::now() + std::chrono::milliseconds(timeout);
		g_thread_state.result = script_value();
		int r = ctx->Prepare(code.func);
		for (uint32_t i = 0; r >= 0 && i < code.parameters.size(); i++) {
			const script_value v = parameter_value(frame, code.parameters[i], target);
			r = v.ptr ? ctx->SetArgAddress(i, v.ptr) : asERROR;
		}
		string error;
		if (r < 0) error = "A variable is not initialized yet";
		else {
			do r = ctx->Execute();
			while (r == asEXECUTION_SUSPENDED && !abort_evaluation && (!g_thread_state.has_deadline || steady::now() < g_thread_state.deadline));
			if (r == asEXECUTION_EXCEPTION) error = string("Exception: ") + ctx->GetExceptionString();
			else if (r == asEXECUTION_SUSPENDED) ctx->Abort();
			if (r == asEXECUTION_ABORTED || r == asEXECUTION_SUSPENDED) error = g_thread_state.has_deadline && steady::now() >= g_thread_state.deadline ? "The expression took too long" : "The expression was aborted";
		}
		GetEngine()->ReturnContext(ctx);
		const script_value result = g_thread_state.result;
		g_thread_state = outer;
		if (!error.empty()) throw debug_error{error};
		return result;
	}
	static void receive_result(asIScriptGeneric* gen);
	void store_result(void* ptr, int type_id) {
		script_value v{ptr, type_id};
		asITypeInfo* type = type_id & asTYPEID_MASK_OBJECT ? GetEngine()->GetTypeInfoById(type_id) : nullptr;
		if (type && type->GetFlags() & asOBJ_SCOPED && type_id & asTYPEID_OBJHANDLE) { // Such an object is destroyed when the expression ends, even if there is a handle.
			ptr = *(void**)ptr;
			type_id = type->GetTypeId();
			v = {ptr, type_id};
			if (!ptr) return;
		}
		if (type && !(type_id & asTYPEID_OBJHANDLE)) {
			if (!hold_reference(v)) {
				v.ptr = GetEngine()->CreateScriptObjectCopy(ptr, type);
				hold(v.ptr, type);
			}
		} else {
			storage.push_back(0);
			v.ptr = &storage.back();
			if (type) {
				void* object = *(void**)ptr;
				*(void**)v.ptr = object;
				if (object) {
					GetEngine()->AddRefScriptObject(object, type);
					hold(object, type);
				}
			} else memcpy(v.ptr, ptr, GetEngine()->GetSizeOfPrimitiveType(type_id));
		}
		g_thread_state.result = v;
	}
	script_value evaluate_code(const frame_info& frame, const string& expression, std::shared_ptr<compiled_code>& code, int timeout) {
		asIScriptFunction* func = frame.ctx->GetFunction(frame.level);
		if (!code || !func || code->in_function != func->GetId()) code = compile(frame, expression);
		return execute(frame, *code, timeout);
	}
	script_value evaluate(const frame_info& frame, const string& expression, int timeout, bool allow_code = true) {
		script_value value;
		if (find_value(frame, expression, value)) return value;
		if (!allow_code) throw debug_error{"No value is available"};
		std::shared_ptr<compiled_code> code;
		value = evaluate_code(frame, expression, code, timeout);
		generation++; // The code may have destroyed what other containers refer to.
		return value;
	}

	// Requests while the script is paused

	int container_for(const script_value& value, const string& expression, const frame_info& frame) {
		const script_value object = dereference(value);
		if (child_count(object) < 1) return 0;
		const bool is_held = hold_reference(object);
		containers.push_back({variable_container::VALUE, frame, object, expression, is_held, generation});
		return containers.size();
	}
	void describe_into(Object::Ptr o, const char* key, const script_value& value, const string& expression, const frame_info& frame, size_t string_limit = 1000) {
		o->set(key, valid_utf8(describe_value(value, string_limit)));
		if (value.type_id != asTYPEID_VOID) o->set("type", type_name(value.type_id));
		const int reference = container_for(value, expression, frame);
		o->set("variablesReference", reference);
		if (!reference) return;
		const script_value object = dereference(value);
		o->set(is_type(GetEngine()->GetTypeInfoById(object.type_id), "array") ? "indexedVariables" : "namedVariables", child_count(object));
	}
	frame_info frame_by_id(int id) {
		if (id > 0 && size_t(id) <= frames.size()) return frames[id - 1];
		if (id > 0) throw debug_error{"This stack frame doesn't exist any more"};
		std::lock_guard<std::mutex> l(mutex);
		return {threads[g_thread_state.id].paused, 0};
	}
	std::vector<named_value> container_values(const variable_container& c, uint32_t start, uint32_t count) {
		std::vector<named_value> result;
		if (c.kind == variable_container::VALUE) {
			if (c.held || c.generation == generation) return children(c.value, c.expression, start, count);
			script_value value;
			if (!c.expression.empty() && find_value(c.frame, c.expression, value)) value = dereference(value);
			return value.ptr && value.type_id == c.value.type_id ? children(value, c.expression, start, count) : result;
		}
		asIScriptFunction* func = c.frame.ctx->GetFunction(c.frame.level);
		if (!func) return result;
		if (c.kind == variable_container::LOCALS) {
			const script_value self = this_object(c.frame);
			if (self.ptr) result.push_back({"this", "this", actual_type(self)});
			std::set<string> names;
			for (uint32_t i = func->GetVarCount(); i-- > 0;) {
				const char* name = nullptr;
				script_value v;
				c.frame.ctx->GetVar(i, c.frame.level, &name);
				if (!name || !*name || !names.insert(name).second) continue; // Without a name it is a temporary value.
				if (find_local(c.frame, name, v)) result.insert(result.begin() + (self.ptr ? 1 : 0), {name, name, v});
				else names.erase(name);
			}
		} else if (asIScriptModule* mod = func->GetModule()) {
			for (uint32_t i = 0; i < mod->GetGlobalVarCount(); i++) {
				const char* name = nullptr, * space = nullptr;
				script_value v;
				mod->GetGlobalVar(i, &name, &space, &v.type_id);
				v.ptr = mod->GetAddressOfGlobalVar(i);
				const string full = space && *space ? string(space) + "::" + name : name;
				result.push_back({full, "::" + full, v});
			}
		}
		return result;
	}
	variable_container& container_by_id(int id) {
		if (id < 1 || size_t(id) > containers.size()) throw debug_error{"This variable doesn't exist any more"};
		return containers[id - 1];
	}
	void stack_trace(const Object::Ptr& request, const Object::Ptr& arguments) {
		const int thread = get(arguments, "threadId", 0);
		asIScriptContext* ctx = nullptr;
		{
			std::lock_guard<std::mutex> l(mutex);
			auto it = threads.find(thread);
			if (it == threads.end() && thread != 1) throw debug_error{"This thread has ended"};
			if (it != threads.end()) ctx = it->second.paused;
		}
		Array::Ptr list = new Array;
		int total = 0;
		const int start = get(arguments, "startFrame", 0), levels = get(arguments, "levels", 0);
		if (!ctx) {
			frames.push_back({nullptr, 0});
			list->add(object({{"id", int(frames.size())}, {"name", string("Busy in a built-in function, not paused")}, {"line", 0}, {"column", 0}, {"presentationHint", string("label")}}));
			total = 1;
		}
		for (uint32_t level = 0; ctx && level < ctx->GetCallstackSize(); level++) {
			asIScriptFunction* func = ctx->GetFunction(level);
			if (!func || level && ctx->GetLineNumber(level) < 1) continue; // Separates a nested call from the code it interrupted, or is generated by Angelscript to create an object.
			const int index = total++;
			if (index < start || levels > 0 && index >= start + levels) continue;
			const char* section_name = nullptr;
			int column = 0;
			const int line = ctx->GetLineNumber(level, &column, &section_name);
			frames.push_back({ctx, level});
			string name = func->GetName();
			if (func->GetObjectName()) name = string(func->GetObjectName()) + "::" + name;
			else if (func->GetNamespace() && *func->GetNamespace()) name = string(func->GetNamespace()) + "::" + name;
			Object::Ptr frame = object({{"id", int(frames.size())}, {"name", valid_utf8(name)}, {"line", line - (lines_from_1 ? 0 : 1)}, {"column", std::max(column, 1) - (columns_from_1 ? 0 : 1)}});
			if (section_name) {
				std::lock_guard<std::recursive_mutex> l(breakpoints_mutex);
				const section_info& s = section(section_name);
				Object::Ptr source = object({{"name", valid_utf8(s.name)}});
				if (!s.path.empty()) source->set("path", valid_utf8(s.path));
				frame->set("source", source);
			}
			list->add(frame);
		}
		respond(request, object({{"stackFrames", list}, {"totalFrames", total}}));
	}
	void handle_paused(const Object::Ptr& request) {
		const string command = get<string>(request, "command", "");
		const Object::Ptr arguments = get_object(request, "arguments");
		if (command == "setBreakpoints" || command == "setFunctionBreakpoints") set_breakpoints(request, true);
		else if (command == "stackTrace") stack_trace(request, arguments);
		else if (command == "scopes") {
			const frame_info frame = frame_by_id(get(arguments, "frameId", 0));
			Array::Ptr list = new Array;
			if (frame.ctx) {
				containers.push_back({variable_container::LOCALS, frame});
				list->add(object({{"name", string("Locals")}, {"presentationHint", string("locals")}, {"variablesReference", int(containers.size())}, {"expensive", false}}));
				containers.push_back({variable_container::GLOBALS, frame});
				list->add(object({{"name", string("Globals")}, {"variablesReference", int(containers.size())}, {"expensive", true}}));
			}
			respond(request, object({{"scopes", list}}));
		} else if (command == "variables") {
			const variable_container container = container_by_id(get(arguments, "variablesReference", 0));
			Array::Ptr list = new Array;
			const bool indexed = container.kind == variable_container::VALUE && is_type(GetEngine()->GetTypeInfoById(container.value.type_id), "array");
			const string filter = get<string>(arguments, "filter", "");
			if (filter.empty() || filter == (indexed ? "indexed" : "named")) {
				for (const named_value& child : container_values(container, std::max(get(arguments, "start", 0), 0), std::max(get(arguments, "count", 0), 0))) {
					Object::Ptr o = object({{"name", valid_utf8(child.name)}});
					describe_into(o, "value", child.value, child.expression, container.frame);
					if (!child.expression.empty()) o->set("evaluateName", child.expression);
					list->add(o);
				}
			}
			respond(request, object({{"variables", list}}));
		} else if (command == "evaluate") {
			const frame_info frame = frame_by_id(get(arguments, "frameId", 0));
			if (!frame.ctx) throw debug_error{"This thread is not paused"};
			const string expression = Poco::trim(get<string>(arguments, "expression", "")), context = get<string>(arguments, "context", "");
			const unsigned int before = generation;
			const script_value value = evaluate(frame, expression, context == "repl" ? 0 : 5000, context != "hover");
			if (generation != before) sync_output();
			Object::Ptr body = object();
			describe_into(body, "result", value, tokenize(expression).size() > 0 && generation == before ? expression : "", frame, context == "repl" || context == "clipboard" ? string::npos : 1000);
			respond(request, body);
			if (generation != before && context == "repl") variables_changed();
		} else if (command == "setVariable") {
			const variable_container container = container_by_id(get(arguments, "variablesReference", 0));
			const string name = get<string>(arguments, "name", "");
			for (const named_value& child : container_values(container, 0, 0)) {
				if (child.name != name) continue;
				if (!child.value.ptr) throw debug_error{name + " is not initialized yet"};
				if (name == "this") throw debug_error{"This can't be changed"};
				const auto code = compile(container.frame, get<string>(arguments, "value", ""), child.value);
				execute(container.frame, *code, 5000, child.value);
				Object::Ptr body = object();
				generation++;
				describe_into(body, "value", child.value, child.expression, container.frame);
				respond(request, body);
				return;
			}
			throw debug_error{"This variable doesn't exist any more"};
		} else if (command == "exceptionInfo") {
			std::unique_lock<std::mutex> l(mutex);
			Object::Ptr body = object({{"exceptionId", valid_utf8(exception_text)}, {"breakMode", string(exception_caught ? "always" : "unhandled")}});
			l.unlock();
			respond(request, body);
		} else { // Only those that continue the script are left.
			std::unique_lock<std::mutex> l(mutex);
			asIScriptContext* ctx = threads[g_thread_state.id].paused;
			int thread = g_thread_state.id;
			const int wanted = get(arguments, "threadId", thread);
			auto it = threads.find(wanted);
			if (it != threads.end() && it->second.paused) {
				thread = wanted;
				ctx = it->second.paused;
			}
			step_thread = thread;
			step_context = ctx;
			step_depth = ctx->GetCallstackSize();
			step = command == "next" ? STEP_NEXT : command == "stepIn" ? STEP_IN : command == "stepOut" ? STEP_RETURN : NO_STEP;
			resume_requested = true;
			l.unlock();
			respond(request, command == "continue" ? object({{"allThreadsContinued", true}}) : Object::Ptr());
		}
	}
	void variables_changed() {
		if (!invalidated_support) return;
		Array::Ptr areas = new Array;
		areas->add(string("variables"));
		send_event("invalidated", object({{"areas", areas}}));
	}
	void modules_changed() { resolve_pending = true; }
};
debug_adapter* g_adapter = nullptr; // Never destroyed, as its threads run until the process ends.

void debug_adapter::receive_result(asIScriptGeneric* gen) {
	if (g_thread_state.evaluating) g_adapter->store_result(gen->GetArgAddress(0), gen->GetArgTypeId(0));
}
} // namespace

bool debug_adapter_start(int port, string& script, std::vector<string>& args) {
	g_adapter = new debug_adapter();
	return g_adapter->start(port, script, args);
}
bool debug_adapter_active() { return g_adapter; }
CDebugger* debug_adapter_create_debugger(asIScriptEngine* engine) {
	g_adapter->SetEngine(engine);
	const uint32_t mask = engine->SetDefaultAccessMask(0xffffffff);
	engine->RegisterGlobalFunction("void nvgt_debug_result(const ?&in)", asFUNCTION(debug_adapter::receive_result), asCALL_GENERIC);
	engine->SetDefaultAccessMask(mask);
	return g_adapter;
}
bool debug_adapter_configure() { return g_adapter->configure(); }
void debug_adapter_compilation_failed(const string& messages) { if (g_adapter) g_adapter->fail_start(messages); }
void debug_adapter_main_begin() { if (g_adapter) g_adapter->main_begin(); }
void debug_adapter_main_end() { if (g_adapter) g_adapter->main_end(); }
void debug_adapter_end(int retcode) { if (g_adapter) g_adapter->end(retcode); }
void debug_adapter_exception(asIScriptContext* ctx) { if (g_adapter) g_adapter->exception(ctx); }
void debug_adapter_thread_end() { if (g_adapter) g_adapter->thread_end(); }
void debug_adapter_modules_changed() { if (g_adapter) g_adapter->modules_changed(); }
#endif
