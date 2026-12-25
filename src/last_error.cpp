/* last_error.cpp - the reason why the last function failed, for get_last_error() and get_last_error_text()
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

#include "last_error.h"
#include "exception_text.h"
#include <new>
#include <system_error>
#include <angelscript.h>
#include <obfuscate.h>
#include <Poco/Error.h>
#include <Poco/Exception.h>
#include <Poco/JSON/JSONException.h>
#include <Poco/Net/NetException.h>
#include <Poco/Net/SSLException.h>
#include <Poco/String.h>
#include <SDL3/SDL_error.h>
#ifdef _WIN32
	#include <winsock2.h>
	#include <windows.h>
#else
	#include <cerrno>
#endif

struct thread_last_error {
	last_error error;
	bool read = false; // Whether the script already got the code, see get_last_error.
	unsigned int count = 0;
};
static thread_local thread_last_error g_last_error;

void set_last_error(const last_error& error) {
	g_last_error.error = error;
	g_last_error.read = false;
	g_last_error.count++;
}
void set_last_error(int code, const std::string& text) { set_last_error(last_error{code, text}); }
last_error peek_last_error() { return g_last_error.error; }
void clear_last_error() { g_last_error.error = last_error(); }
unsigned int last_error_count() { return g_last_error.count; }

int get_system_error() {
	#ifdef _WIN32
	return GetLastError();
	#else
	return errno;
	#endif
}
void clear_system_error() {
	#ifdef _WIN32
	SetLastError(0);
	#else
	errno = 0;
	#endif
}
// Returns LAST_ERROR_UNKNOWN for anything without a code of its own.
static int code_from_system_error(int e) {
	switch (e) {
		#ifdef _WIN32
		case ERROR_FILE_NOT_FOUND: case ERROR_PATH_NOT_FOUND: case ERROR_INVALID_DRIVE: case ERROR_BAD_NETPATH: case ERROR_BAD_NET_NAME: case ERROR_MOD_NOT_FOUND: case ERROR_PROC_NOT_FOUND: return LAST_ERROR_NOT_FOUND;
		case ERROR_FILE_EXISTS: case ERROR_ALREADY_EXISTS: return LAST_ERROR_ALREADY_EXISTS;
		case ERROR_ACCESS_DENIED: case ERROR_WRITE_PROTECT: case ERROR_PRIVILEGE_NOT_HELD: case ERROR_ELEVATION_REQUIRED: case ERROR_VIRUS_INFECTED: case WSAEACCES: return LAST_ERROR_ACCESS_DENIED;
		case ERROR_SHARING_VIOLATION: case ERROR_LOCK_VIOLATION: case ERROR_BUSY: case ERROR_USER_MAPPED_FILE: case ERROR_CURRENT_DIRECTORY: case WSAEADDRINUSE: return LAST_ERROR_IN_USE;
		case ERROR_DIR_NOT_EMPTY: return LAST_ERROR_NOT_EMPTY;
		case ERROR_INVALID_NAME: case ERROR_BAD_PATHNAME: case ERROR_FILENAME_EXCED_RANGE: case ERROR_DIRECTORY: return LAST_ERROR_INVALID_PATH;
		case ERROR_DISK_FULL: case ERROR_HANDLE_DISK_FULL: case ERROR_DISK_QUOTA_EXCEEDED: return LAST_ERROR_DISK_FULL;
		case ERROR_READ_FAULT: case ERROR_CRC: case ERROR_SECTOR_NOT_FOUND: case ERROR_FILE_CORRUPT: case ERROR_DISK_CORRUPT: return LAST_ERROR_READ;
		case ERROR_WRITE_FAULT: case ERROR_BROKEN_PIPE: case ERROR_NO_DATA: return LAST_ERROR_WRITE;
		case ERROR_NOT_ENOUGH_MEMORY: case ERROR_OUTOFMEMORY: return LAST_ERROR_OUT_OF_MEMORY;
		case ERROR_NOT_SUPPORTED: case ERROR_CALL_NOT_IMPLEMENTED: case ERROR_INVALID_FUNCTION: return LAST_ERROR_NOT_SUPPORTED;
		case ERROR_INVALID_PARAMETER: return LAST_ERROR_INVALID_ARGUMENT;
		case ERROR_BAD_EXE_FORMAT: case ERROR_BAD_FORMAT: return LAST_ERROR_INVALID_DATA;
		case ERROR_CANCELLED: return LAST_ERROR_CANCELED;
		case ERROR_SEM_TIMEOUT: case WAIT_TIMEOUT: case WSAETIMEDOUT: return LAST_ERROR_TIMEOUT;
		case WSAHOST_NOT_FOUND: case WSATRY_AGAIN: case WSANO_RECOVERY: case WSANO_DATA: return LAST_ERROR_HOST_NOT_FOUND;
		case WSAECONNREFUSED: case WSAENETDOWN: case WSAENETUNREACH: case WSAEHOSTDOWN: case WSAEHOSTUNREACH: case WSAEADDRNOTAVAIL: return LAST_ERROR_CONNECTION_FAILED;
		case WSAECONNRESET: case WSAECONNABORTED: case WSAENETRESET: case WSAESHUTDOWN: case WSAENOTCONN: return LAST_ERROR_CONNECTION_LOST;
		#else
		case ENOENT: case ENXIO: case ENODEV: return LAST_ERROR_NOT_FOUND;
		case EEXIST: return LAST_ERROR_ALREADY_EXISTS;
		case EACCES: case EPERM: case EROFS: return LAST_ERROR_ACCESS_DENIED;
		case EBUSY: case ETXTBSY: case EADDRINUSE: return LAST_ERROR_IN_USE;
		case ENOTEMPTY: return LAST_ERROR_NOT_EMPTY;
		case ENOTDIR: case EISDIR: case ENAMETOOLONG: case ELOOP: return LAST_ERROR_INVALID_PATH;
		case ENOSPC: case EDQUOT: return LAST_ERROR_DISK_FULL;
		case EPIPE: return LAST_ERROR_WRITE;
		case ENOMEM: return LAST_ERROR_OUT_OF_MEMORY;
		case ENOSYS: case ENOTSUP: return LAST_ERROR_NOT_SUPPORTED;
		case EINVAL: return LAST_ERROR_INVALID_ARGUMENT;
		case ENOEXEC: return LAST_ERROR_INVALID_DATA;
		case ECANCELED: return LAST_ERROR_CANCELED;
		case ETIMEDOUT: return LAST_ERROR_TIMEOUT;
		case ECONNREFUSED: case ENETDOWN: case ENETUNREACH: case EHOSTUNREACH: case EADDRNOTAVAIL: return LAST_ERROR_CONNECTION_FAILED;
		case ECONNRESET: case ECONNABORTED: case ENOTCONN: return LAST_ERROR_CONNECTION_LOST;
		#endif
	}
	return LAST_ERROR_UNKNOWN;
}
static std::string system_error_message(int e) { return Poco::trim(Poco::Error::getMessage(e)); } // Windows ends its messages with a new line.
int get_sdl_system_error() {
	#ifdef _WIN32
	// SDL has already reset the value of GetLastError() when it returns, but its text ends with the message of the system.
	const std::string text = SDL_GetError();
	for (int e = 1; e < 1300; e++) { // The codes for files, processes and libraries.
		if (code_from_system_error(e) == LAST_ERROR_UNKNOWN) continue;
		const std::string message = system_error_message(e);
		if (!message.empty() && text.ends_with(message)) return e;
	}
	return 0;
	#else
	return get_system_error();
	#endif
}
static last_error describe_system_error(int e, const std::string& subject) {
	const std::string message = system_error_message(e);
	return {code_from_system_error(e), subject.empty() ? message : subject + ": " + message};
}

template <class T> static bool is(const std::exception& e) { return dynamic_cast<const T*>(&e) != nullptr; }
// The order matters, as many of these classes derive from others.
static int code_from_exception(const std::exception& e) {
	using namespace Poco;
	using namespace Poco::Net;
	if (const error_code_exception* coded = dynamic_cast<const error_code_exception*>(&e)) return coded->code;
	if (is<FileNotFoundException>(e) || is<PathNotFoundException>(e) || is<NotFoundException>(e)) return LAST_ERROR_NOT_FOUND;
	if (is<FileExistsException>(e) || is<ExistsException>(e)) return LAST_ERROR_ALREADY_EXISTS;
	if (is<FileAccessDeniedException>(e) || is<FileReadOnlyException>(e) || is<NoPermissionException>(e)) return LAST_ERROR_ACCESS_DENIED;
	if (is<DirectoryNotEmptyException>(e)) return LAST_ERROR_NOT_EMPTY;
	if (is<PathSyntaxException>(e)) return LAST_ERROR_INVALID_PATH;
	if (is<ReadFileException>(e)) return LAST_ERROR_READ;
	if (is<WriteFileException>(e)) return LAST_ERROR_WRITE;
	if (is<Poco::TimeoutException>(e)) return LAST_ERROR_TIMEOUT;
	if (is<DNSException>(e)) return LAST_ERROR_HOST_NOT_FOUND;
	if (is<ConnectionRefusedException>(e)) return LAST_ERROR_CONNECTION_FAILED;
	if (is<ConnectionResetException>(e) || is<ConnectionAbortedException>(e)) return LAST_ERROR_CONNECTION_LOST;
	if (is<SSLException>(e)) return LAST_ERROR_TLS;
	if (const IOException* io = dynamic_cast<const IOException*>(&e)) {
		const int code = io->code() ? code_from_system_error(io->code()) : LAST_ERROR_UNKNOWN;
		if (code != LAST_ERROR_UNKNOWN) return code;
	}
	if (is<NoMessageException>(e)) return LAST_ERROR_CONNECTION_LOST; // The server closed the connection instead of answering.
	if (is<InvalidAddressException>(e) || is<RegularExpressionException>(e)) return LAST_ERROR_INVALID_ARGUMENT;
	if (is<MessageException>(e) || is<DataException>(e) || is<JSON::JSONException>(e) || is<BadCastException>(e)) return LAST_ERROR_INVALID_DATA;
	if (is<NetException>(e)) return LAST_ERROR_NETWORK;
	if (is<InvalidArgumentException>(e) || is<RangeException>(e) || is<std::invalid_argument>(e) || is<std::out_of_range>(e)) return LAST_ERROR_INVALID_ARGUMENT;
	if (is<IllegalStateException>(e) || is<InvalidAccessException>(e)) return LAST_ERROR_INVALID_STATE;
	if (is<NotImplementedException>(e) || is<PropertyNotSupportedException>(e) || is<UnknownURISchemeException>(e)) return LAST_ERROR_NOT_SUPPORTED;
	if (is<OutOfMemoryException>(e) || is<std::bad_alloc>(e)) return LAST_ERROR_OUT_OF_MEMORY;
	if (const std::system_error* system = dynamic_cast<const std::system_error*>(&e)) {
		if (system->code().category() == std::system_category()) return code_from_system_error(system->code().value());
	}
	const Poco::Exception* poco = dynamic_cast<const Poco::Exception*>(&e);
	return poco && poco->code() ? code_from_system_error(poco->code()) : LAST_ERROR_UNKNOWN;
}
last_error describe_exception(const std::exception& e, const std::string& subject) {
	const Poco::Exception* poco = dynamic_cast<const Poco::Exception*>(&e);
	if (!subject.empty() && poco && poco->code() && dynamic_cast<const Poco::FileException*>(poco)) {
		last_error result = describe_system_error(poco->code(), subject);
		if (result.code == LAST_ERROR_UNKNOWN) result.code = code_from_exception(e);
		return result;
	}
	const std::string text = poco ? exception_text(*poco) : e.what();
	return {code_from_exception(e), subject.empty() || text.find(subject) != std::string::npos ? text : subject + ": " + text};
}
void set_last_error(const std::exception& e, const std::string& subject) { set_last_error(describe_exception(e, subject)); }
void set_last_system_error(int system_error, const std::string& subject, const std::string& fallback, int fallback_code) {
	if (system_error == 0) return set_last_error(fallback_code, fallback.empty() || subject.empty() ? subject + fallback : subject + ": " + fallback);
	last_error error = describe_system_error(system_error, subject);
	if (error.code == LAST_ERROR_UNKNOWN) error.code = fallback_code;
	set_last_error(error);
}
void set_last_sdl_error(const std::string& subject, int fallback_code) {
	set_last_system_error(get_sdl_system_error(), subject, SDL_GetError(), fallback_code);
}

static void set_last_error_from_plugin(int code, const char* text) { set_last_error(code, text ? without_source_location(text) : ""); }

// The text describes the error that this function returned last, or the one that it will return next if there is a newer one. So a script can read both in any order.
static int get_last_error() {
	if (g_last_error.read) g_last_error.error = last_error();
	g_last_error.read = true;
	return g_last_error.error.code;
}
static std::string get_last_error_text() { return g_last_error.error.text; }

void RegisterLastError(asIScriptEngine* engine) {
	engine->SetUserData((void*)set_last_error_from_plugin, NVGT_SET_LAST_ERROR_USERDATA);
	engine->RegisterEnum(_O("last_error_code"));
	#define X(name) engine->RegisterEnumValue(_O("last_error_code"), _O(#name), name);
	X(LAST_ERROR_CANCELED) X(LAST_ERROR_NONE) X(LAST_ERROR_UNKNOWN) X(LAST_ERROR_INVALID_ARGUMENT) X(LAST_ERROR_INVALID_STATE) X(LAST_ERROR_NOT_SUPPORTED) X(LAST_ERROR_OUT_OF_MEMORY)
	X(LAST_ERROR_NOT_FOUND) X(LAST_ERROR_ALREADY_EXISTS) X(LAST_ERROR_ACCESS_DENIED) X(LAST_ERROR_IN_USE) X(LAST_ERROR_NOT_EMPTY) X(LAST_ERROR_INVALID_PATH) X(LAST_ERROR_DISK_FULL)
	X(LAST_ERROR_READ) X(LAST_ERROR_WRITE) X(LAST_ERROR_INVALID_DATA) X(LAST_ERROR_DECRYPTION) X(LAST_ERROR_TIMEOUT) X(LAST_ERROR_HOST_NOT_FOUND) X(LAST_ERROR_CONNECTION_FAILED)
	X(LAST_ERROR_CONNECTION_LOST) X(LAST_ERROR_TLS) X(LAST_ERROR_NETWORK) X(LAST_ERROR_AUDIO_DEVICE)
	#undef X
	engine->RegisterGlobalFunction(_O("int get_last_error()"), asFUNCTION(get_last_error), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("string get_last_error_text()"), asFUNCTION(get_last_error_text), asCALL_CDECL);
}
