/* asset_files.cpp - access to the files inside of an Android package through normal paths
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
#include <array>
#include <filesystem>
#include <Poco/Glob.h>
#include <Poco/File.h>
#include <Poco/Path.h>
#include <SDL3/SDL.h>
#include "asset_files.h"
#if defined(__ANDROID__) && !SDL_VERSION_ATLEAST(3, 4, 8)
	#error SDL 3.4.8 or newer is required on Android, because older versions can't list the assets of a package. Update the Android development files.
#endif

// These are set before the script starts, and only read from then on.
static bool g_has_assets = false;
static std::string g_asset_source;
static std::vector<std::vector<std::string>> g_asset_roots; // The directory as it was given and as the system calls it, which can differ if it contains links.

static std::vector<std::string> split_path(const std::string& path) {
	std::vector<std::string> parts;
	std::string part;
	for (size_t i = 0; i <= path.size(); i++) {
		if (i < path.size() && path[i] != '/' && path[i] != '\\') {
			part += path[i];
			continue;
		}
		if (part == "..") {
			if (!parts.empty()) parts.pop_back();
		} else if (!part.empty() && part != ".") parts.push_back(part);
		part.clear();
	}
	return parts;
}
static std::string join_path(const std::vector<std::string>& parts, size_t first = 0) {
	std::string result;
	for (size_t i = first; i < parts.size(); i++) result += (i > first ? "/" : "") + parts[i];
	return result;
}
static std::string current_directory() {
	std::error_code error;
	const std::u8string path = std::filesystem::current_path(error).generic_u8string();
	return std::string(path.begin(), path.end());
}
static bool is_absolute(const std::string& path) { return !path.empty() && (path[0] == '/' || path[0] == '\\' || path.size() > 1 && path[1] == ':'); }
static bool is_uri(const std::string& path) { return path.find("://") != std::string::npos; } // Such as content:// for a file that another app shares.
// The program may still be where Android starts it, which no path can sensibly be relative to. SDL uses the internal storage then, and so do we.
static bool uses_current_directory(const std::string& current) { return !current.empty() && current != "/"; }
static std::string make_absolute(const std::string& path) {
	if (is_absolute(path) || is_uri(path)) return path;
	const std::string current = current_directory();
	return uses_current_directory(current) ? current + (current.ends_with('/') ? "" : "/") + path : path;
}
static bool real_path_exists(const std::string& path) {
	std::error_code error;
	return std::filesystem::exists(std::filesystem::path((const char8_t*)path.c_str()), error);
}
// Converts a path to one that is relative to the assets.
static bool get_asset_name(const std::string& path, std::string& name) {
	if (!g_has_assets || path.empty() || is_uri(path)) return false;
	const std::string absolute = make_absolute(path);
	const std::vector<std::string> parts = split_path(absolute);
	if (!is_absolute(absolute)) {
		name = join_path(parts);
		return true;
	}
	for (const auto& root : g_asset_roots) {
		if (parts.size() < root.size() || !std::equal(root.begin(), root.end(), parts.begin())) continue;
		name = join_path(parts, root.size());
		return true;
	}
	return false;
}
static std::string get_source_path(const std::string& name) { return g_asset_source.empty() ? name : g_asset_source + "/" + name; }
// The path for functions of SDL that get information about assets or list them.
static std::string get_info_path(const std::string& name) {
	if (!g_asset_source.empty()) return get_source_path(name);
	// SDL looks for a real file or directory in the internal storage first, and then never tells about the assets of a directory that also exists there, which includes the root. SDL and the system both ignore repeated slashes, but the system refuses paths of 4096 bytes or more. So only an asset can be found this way.
	return name.empty() ? "/" : std::string(4096, '/') + name;
}
static bool get_asset_info(const std::string& name, asset_info& info) {
	if (name.empty()) {
		info = {true, 0};
		return true;
	}
	SDL_PathInfo result;
	if (SDL_GetPathInfo(get_info_path(name).c_str(), &result) && result.type != SDL_PATHTYPE_NONE) {
		info = {result.type == SDL_PATHTYPE_DIRECTORY, result.type == SDL_PATHTYPE_DIRECTORY ? 0 : int64_t(result.size)};
		return true;
	}
	// SDL reads the list of assets by itself, but the system opens them. If the former fails, they can still be used.
	SDL_IOStream* stream = SDL_IOFromFile(get_source_path(name).c_str(), "rb");
	if (!stream) return false;
	info = {false, std::max<int64_t>(SDL_GetIOSize(stream), 0)};
	SDL_CloseIO(stream);
	return true;
}

void set_asset_root(const std::string& root, const std::string& source) {
	g_asset_roots = {split_path(root)};
	std::error_code error;
	const std::u8string canonical = std::filesystem::canonical(std::filesystem::path((const char8_t*)root.c_str()), error).generic_u8string();
	if (!error) g_asset_roots.push_back(split_path(std::string(canonical.begin(), canonical.end())));
	g_asset_source = source;
	g_has_assets = true;
	// The first time, SDL reads the list of the package's files and connects to the system, which only one thread may do.
	const std::string path = get_info_path("a");
	SDL_GetPathInfo(path.c_str(), nullptr);
	if (SDL_IOStream* stream = SDL_IOFromFile(path.c_str(), "rb")) SDL_CloseIO(stream);
}

bool find_asset(const std::string& path, asset_info* info) {
	std::string name;
	asset_info result;
	if (!get_asset_name(path, name) || real_path_exists(make_absolute(path)) || !get_asset_info(name, result)) return false;
	if (info) *info = result;
	return true;
}

std::string get_sdl_read_path(const std::string& path) {
	std::string name;
	const std::string absolute = make_absolute(path);
	if (!get_asset_name(path, name)) return g_has_assets ? absolute : path; // On Android, SDL would look for a relative path in the internal storage and then in the package, whatever the current directory is.
	asset_info info;
	if (real_path_exists(absolute)) return absolute;
	return get_asset_info(name, info) && !info.directory ? get_source_path(name) : absolute;
}

SDL_IOStream* open_file(const std::string& path, const std::string& mode) {
	if (!g_has_assets) return SDL_IOFromFile(path.c_str(), mode.c_str());
	if (mode.find_first_of("wa+") == std::string::npos) return SDL_IOFromFile(get_sdl_read_path(path).c_str(), mode.c_str());
	prepare_asset_for_writing(path, mode.find('w') == std::string::npos);
	return SDL_IOFromFile(make_absolute(path).c_str(), mode.c_str());
}

bool make_asset_directory(const std::string& path) {
	asset_info info;
	if (!find_asset(path, &info) || !info.directory) return false;
	std::error_code error;
	const std::string absolute = make_absolute(path);
	std::filesystem::create_directories(std::filesystem::path((const char8_t*)absolute.c_str()), error);
	return !error;
}

void prepare_asset_for_writing(const std::string& path, bool keep_content) {
	if (!g_has_assets) return;
	const size_t slash = path.find_last_of("/\\");
	if (slash != std::string::npos && slash > 0) make_asset_directory(path.substr(0, slash));
	if (keep_content && find_asset(path)) copy_asset(path, path);
}

static bool copy_asset_file(const std::string& name, const std::string& target) {
	SDL_IOStream* in = SDL_IOFromFile(get_source_path(name).c_str(), "rb");
	if (!in) return false;
	SDL_IOStream* out = SDL_IOFromFile(target.c_str(), "wb");
	if (!out) {
		SDL_CloseIO(in);
		return false;
	}
	std::array<char, 16384> buffer;
	size_t size;
	bool success = true;
	while (success && (size = SDL_ReadIO(in, buffer.data(), buffer.size())) > 0) success = SDL_WriteIO(out, buffer.data(), size) == size;
	if (SDL_GetIOStatus(in) == SDL_IO_STATUS_ERROR) success = false;
	SDL_CloseIO(in);
	if (!SDL_CloseIO(out)) success = false; // The last part may only be written now.
	std::error_code error;
	if (!success) std::filesystem::remove(std::filesystem::path((const char8_t*)target.c_str()), error); // It would hide the asset.
	return success;
}
static std::vector<std::string> list_asset_names(const std::string& name) {
	std::vector<std::string> names;
	SDL_EnumerateDirectory(get_info_path(name).c_str(), [](void* list, const char*, const char* entry) {
		((std::vector<std::string>*)list)->push_back(entry);
		return SDL_ENUM_CONTINUE;
	}, &names);
	std::sort(names.begin(), names.end());
	return names;
}
static bool copy_asset_tree(const std::string& path, const std::string& name, const std::string& target) {
	asset_info info;
	if (!get_asset_info(name, info)) return true;
	std::error_code error;
	const std::filesystem::path real((const char8_t*)path.c_str());
	if (std::filesystem::exists(real, error) && !(info.directory && std::filesystem::is_directory(real, error))) return true;
	if (!info.directory) return copy_asset_file(name, target);
	std::filesystem::create_directories(std::filesystem::path((const char8_t*)target.c_str()), error);
	if (error) return false;
	for (const std::string& entry : list_asset_names(name)) if (!copy_asset_tree(path + "/" + entry, name.empty() ? entry : name + "/" + entry, target + "/" + entry)) return false;
	return true;
}
bool copy_asset(const std::string& path, const std::string& target) {
	std::string name;
	return !get_asset_name(path, name) || copy_asset_tree(make_absolute(path), name, make_absolute(target));
}

std::vector<std::string> list_assets(const std::string& directory, bool directories) {
	std::vector<std::string> result;
	std::string name;
	if (!get_asset_name(directory, name)) return result;
	for (const std::string& entry : list_asset_names(name)) {
		asset_info info;
		if (get_asset_info(name.empty() ? entry : name + "/" + entry, info) && info.directory == directories) result.push_back(entry);
	}
	return result;
}

static void glob_assets(const std::string& directory, const std::vector<std::string>& pattern, size_t index, bool directories_only, int options, std::vector<std::string>& result) {
	const std::string& part = pattern[index];
	const bool last = index + 1 == pattern.size();
	std::vector<std::string> names;
	if (part.find_first_of("*?[\\") == std::string::npos && !(options & Poco::Glob::GLOB_CASELESS) || part == "..") names.push_back(part);
	else {
		std::string name;
		if (!get_asset_name(directory.empty() ? "." : directory, name)) return;
		Poco::Glob glob(part, options);
		for (const std::string& entry : list_asset_names(name)) if (glob.match(entry)) names.push_back(entry);
	}
	for (const std::string& entry : names) {
		std::string name;
		asset_info info;
		if (!get_asset_name(directory + entry, name) || !get_asset_info(name, info)) continue;
		if (last && (info.directory || !directories_only)) result.push_back(directory + entry + (info.directory ? "/" : ""));
		else if (!last && info.directory) glob_assets(directory + entry + "/", pattern, index + 1, directories_only, options, result);
	}
}
std::vector<std::string> glob_assets(const std::string& pattern, int options) {
	std::vector<std::string> result, parts;
	if (!g_has_assets || pattern.empty() || is_uri(pattern)) return result;
	std::string part;
	const char separator = pattern.find('/') == std::string::npos ? '\\' : '/'; // Poco makes the same guess. Next to slashes, a backslash makes the character after it an ordinary one.
	for (const char c : pattern + separator) {
		if (c != separator) part += c;
		else {
			if (!part.empty() && part != ".") parts.push_back(part);
			part.clear();
		}
	}
	if (!parts.empty()) glob_assets(pattern[0] == separator ? "/" : "", parts, 0, pattern.back() == separator, options, result);
	return result;
}
