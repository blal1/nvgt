/* plugin_verification.cpp - verifies the libraries that a compiled program loads for its plugins
 * A plugin has access to the script engine and thus to the bytecode of a game, so a player could replace its library with one that reads what should stay private. To make this harder, the compiler stores a digest of each library with the bytecode, and the game compares the files with them before any of their code can run.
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

#ifdef _WIN32
	#define NOMINMAX
	#define WIN32_LEAN_AND_MEAN
	#include <windows.h>
#else
	#include <errno.h>
	#include <fcntl.h>
	#include <sys/stat.h>
	#include <unistd.h>
#endif
#include <algorithm>
#include <filesystem>
#include <map>
#include <Poco/BinaryReader.h>
#include <Poco/BinaryWriter.h>
#include <Poco/Environment.h>
#include <Poco/Error.h>
#include <Poco/Format.h>
#include <Poco/Path.h>
#include <Poco/String.h>
#include <Poco/StringTokenizer.h>
#include <Poco/UnicodeConverter.h>
#include <SDL3/SDL.h>
#include "library_digest.h"
#include "plugin_verification.h"
#include "xplatform.h"

using namespace Poco;

namespace {
	class library_file { // On Windows nobody can write to, delete or rename the file or the directories it is in while it is open.
	public:
		enum status { OPENED, MISSING, UNREADABLE };
		std::string path, digest, error;
		library_file() = default;
		library_file(const library_file&) = delete;
		library_file& operator=(const library_file&) = delete;
		~library_file() { close(); }
		status open(const std::string& file_path) {
			path = file_path;
			std::string data;
			const status result = read(data);
			if (result == OPENED) digest = library_digest(data);
			return result;
		}
	#ifdef _WIN32
		void close() {
			if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
			handle = INVALID_HANDLE_VALUE;
		}
		SDL_SharedObject* load() {
			// Prefer the libraries next to this one to those next to the program. If one that it needs is not there, search in the usual order.
			HMODULE module = LoadLibraryExW(path_u.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
			if (!module && GetLastError() == ERROR_MOD_NOT_FOUND) module = LoadLibraryW(path_u.c_str());
			if (!module) error = Error::getMessage(GetLastError());
			return reinterpret_cast<SDL_SharedObject*>(module); // This is also what SDL_LoadObject returns.
		}
	private:
		HANDLE handle = INVALID_HANDLE_VALUE;
		std::wstring path_u;
		status read(std::string& data) {
			UnicodeConverter::convert(path, path_u);
			if (path_u.size() >= MAX_PATH && !path_u.starts_with(L"\\\\")) path_u = L"\\\\?\\" + path_u;
			for (int i = 0; i < 40; i++) { // An antivirus program or an updater can have the file open for a moment.
				if (i) Sleep(25);
				handle = CreateFileW(path_u.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
				if (handle != INVALID_HANDLE_VALUE || GetLastError() != ERROR_SHARING_VIOLATION) break;
			}
			if (handle == INVALID_HANDLE_VALUE) {
				const DWORD code = GetLastError();
				error = Error::getMessage(code);
				return code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND || code == ERROR_INVALID_NAME ? MISSING : UNREADABLE;
			}
			LARGE_INTEGER size;
			bool success = GetFileSizeEx(handle, &size);
			if (success) data.resize(size.QuadPart);
			for (size_t pos = 0; success && pos < data.size();) {
				DWORD count = 0;
				success = ReadFile(handle, &data[pos], DWORD(std::min<size_t>(data.size() - pos, 1 << 24)), &count, nullptr) && count;
				pos += count;
			}
			if (!success) {
				error = Error::getMessage(GetLastError());
				return UNREADABLE;
			}
			// A link in the path could be changed to lead to another file, so load the library from where this one really is.
			std::wstring final_path(32768, 0);
			final_path.resize(GetFinalPathNameByHandleW(handle, final_path.data(), DWORD(final_path.size()), FILE_NAME_NORMALIZED));
			if (!final_path.empty() && final_path.size() < 32768) {
				path_u = final_path;
				if (path_u.starts_with(L"\\\\?\\UNC\\")) final_path = L"\\\\" + path_u.substr(8);
				else if (path_u.starts_with(L"\\\\?\\") && path_u.size() > 5 && path_u[5] == L':') final_path = path_u.substr(4);
				if (final_path.size() < MAX_PATH) path_u = final_path;
			}
			return OPENED;
		}
	#else
		void close() {}
		SDL_SharedObject* load() {
			// A library must be loaded by its path, as it finds others relative to it. Thus make sure that the path still leads to the file that was read. Somebody could change it right after that, but whoever can do this can also use LD_PRELOAD.
			struct stat now;
			if (stat(path.c_str(), &now) || !same_file(now)) {
				error = "the file has just been changed";
				return nullptr;
			}
			SDL_SharedObject* object = SDL_LoadObject(path.c_str());
			if (!object) error = SDL_GetError();
			return object;
		}
	private:
		struct stat info;
		bool same_file(const struct stat& other) const {
			#ifdef __APPLE__
			const timespec& a = info.st_ctimespec, & b = other.st_ctimespec;
			#else
			const timespec& a = info.st_ctim, & b = other.st_ctim;
			#endif
			return info.st_dev == other.st_dev && info.st_ino == other.st_ino && info.st_size == other.st_size && a.tv_sec == b.tv_sec && a.tv_nsec == b.tv_nsec;
		}
		status read(std::string& data) {
			const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
			if (fd < 0) {
				const int code = errno;
				error = Error::getMessage(code);
				return code == ENOENT || code == ENOTDIR ? MISSING : UNREADABLE;
			}
			bool success = !fstat(fd, &info) && S_ISREG(info.st_mode);
			if (success) data.resize(info.st_size);
			for (size_t pos = 0; success && pos < data.size();) {
				const ssize_t count = ::read(fd, &data[pos], data.size() - pos);
				if (count < 0 && errno == EINTR) continue;
				success = count > 0;
				if (success) pos += count;
			}
			if (!success) error = errno ? Error::getMessage(errno) : "it could not be read";
			::close(fd);
			return success ? OPENED : UNREADABLE;
		}
	#endif
	};
}

void write_plugin_libraries(BinaryWriter& bw, const std::vector<plugin_library>& libraries) {
	bw.write7BitEncoded(uint32_t(libraries.size()));
	for (const plugin_library& l : libraries) bw << l.file_name << l.digest << l.required;
}
bool read_plugin_libraries(BinaryReader& br, std::vector<plugin_library>& libraries) {
	uint32_t count = 0;
	br.read7BitEncoded(count);
	for (uint32_t i = 0; i < count && br.good(); i++) {
		plugin_library l;
		br >> l.file_name >> l.digest >> l.required;
		libraries.push_back(l);
	}
	return br.good();
}
std::string get_library_file_digest(const std::string& path) {
	library_file f;
	return f.open(path) == library_file::OPENED ? f.digest : "";
}

#ifdef NVGT_STUB
static std::map<std::string, std::unique_ptr<library_file>> g_verified_libraries; // The file is null if the library wasn't found.

static std::string library_key(const std::string& file_name) {
	#if defined(_WIN32) || defined(__APPLE__)
	return toLower(file_name); // File names are usually not case sensitive there.
	#else
	return file_name;
	#endif
}
// The directories of the program where the system looks for the libraries of plugins, in the same order.
static std::vector<std::string> get_library_directories() {
	std::vector<std::string> result;
	#ifdef __ANDROID__
	result.push_back(Path(android_get_main_shared_object()).makeParent().toString());
	#else
	Path program = Path(Path::self());
	#ifdef __APPLE__
	std::error_code ec;
	std::filesystem::path resolved = std::filesystem::canonical(program.toString(), ec);
	if (!ec) program = Path(resolved.string());
	#endif
	program.makeParent();
	result.push_back(program.toString());
	result.push_back(Path(program).pushDirectory("lib").toString());
	#ifdef __APPLE__
	result.push_back(Path(program).makeParent().pushDirectory("Frameworks").toString());
	#endif
	#endif
	return result;
}
// Directories that the user of the computer has chosen, which can contain unrelated libraries of the same name.
static std::vector<std::string> get_system_library_directories() {
	#ifdef _WIN32
	const std::string variable = "PATH";
	#elif defined(__APPLE__)
	const std::string variable = "DYLD_LIBRARY_PATH";
	#else
	const std::string variable = "LD_LIBRARY_PATH";
	#endif
	std::vector<std::string> result;
	for (const std::string& directory : StringTokenizer(Environment::get(variable, ""), std::string(1, Path::pathSeparator()), StringTokenizer::TOK_TRIM | StringTokenizer::TOK_IGNORE_EMPTY)) {
		Path p;
		if (p.tryParse(directory) && p.isAbsolute()) result.push_back(p.makeDirectory().toString());
	}
	return result;
}

bool verify_plugin_libraries(const std::vector<plugin_library>& libraries, bool need_files, std::string& error) {
	const std::vector<std::string> directories = get_library_directories(), system_directories = get_system_library_directories();
	for (const plugin_library& l : libraries) {
		const std::string key = library_key(l.file_name);
		if (g_verified_libraries.contains(key)) continue;
		auto is_known = [&](const library_file& f) {
			return std::any_of(libraries.begin(), libraries.end(), [&](const plugin_library& other) { return library_key(other.file_name) == key && other.digest == f.digest; });
		};
		std::unique_ptr<library_file>& verified = g_verified_libraries[key];
		std::vector<std::unique_ptr<library_file>> copies;
		for (const std::string& directory : directories) {
			auto f = std::make_unique<library_file>();
			const library_file::status status = f->open(directory + l.file_name);
			if (status == library_file::MISSING) continue;
			if (status == library_file::UNREADABLE) {
				error = format("The file %s could not be read. If this happens again, please reinstall the program. %s", f->path, trim(f->error));
				return false;
			}
			if (!is_known(*f)) {
				error = format("The file %s is not the one that this program was made with. It may be damaged, or something may have replaced it. Please reinstall the program.", f->path);
				return false;
			}
			if (!verified) verified = std::move(f);
			else g_verified_libraries["*" + f->path] = std::move(f); // Another library could be given this copy, so keep it open too.
		}
		for (const std::string& directory : system_directories) {
			if (verified) break;
			auto f = std::make_unique<library_file>();
			if (f->open(directory + l.file_name) == library_file::OPENED && is_known(*f)) verified = std::move(f);
		}
		if (!verified && l.required && need_files) {
			error = format("The file %s is missing. Please reinstall the program.", l.file_name);
			return false;
		}
	}
	return true;
}
bool is_plugin_library_verified(const std::string& file_name) { return g_verified_libraries.contains(library_key(file_name)); }
SDL_SharedObject* load_verified_plugin_library(const std::string& file_name, std::string& error) {
	const std::unique_ptr<library_file>& f = g_verified_libraries[library_key(file_name)];
	if (!f) {
		error = format("the file %s is missing", file_name);
		return nullptr;
	}
	SDL_SharedObject* result = f->load();
	if (!result) error = trim(f->error);
	return result;
}
void release_verified_plugin_libraries() {
	for (auto& f : g_verified_libraries) {
		if (f.second) f.second->close();
	}
}
#endif
