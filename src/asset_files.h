/* asset_files.h - access to the files inside of an Android package through normal paths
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
#include <cstdint>
#include <string>
#include <vector>
#include <SDL3/SDL_iostream.h>

/*
 * On other systems, the assets of a compiled game are files in the directory that it starts in. On Android they stay inside of the package, where only the system can open them.
 * These functions make both the same: the assets appear as read only files in the directory given to set_asset_root. A real file always comes before an asset with the same path, so nothing that a path meant before changes.
 * Without a call to set_asset_root there are no assets, and all of this does nothing but call SDL.
*/
struct asset_info {
	bool directory = false;
	int64_t size = 0;
};
// Source is the directory that contains the assets, or an empty string for those of the package, which SDL finds by their relative path.
void set_asset_root(const std::string& root, const std::string& source = "");
// Whether this path refers to an asset, false if there is a real file.
bool find_asset(const std::string& path, asset_info* info = nullptr);
// The path that SDL must be given to read this file.
std::string get_sdl_read_path(const std::string& path);
// Like SDL_IOFromFile, but relative paths always begin at the current directory, and assets are found.
SDL_IOStream* open_file(const std::string& path, const std::string& mode);
// To be called before a real file is opened for writing: creates the directory if there only is one among the assets, and copies the asset if its content is to be kept.
void prepare_asset_for_writing(const std::string& path, bool keep_content);
bool copy_asset(const std::string& path, const std::string& target); // Directories are copied with everything in them, except what real files replace. Succeeds if there is nothing to copy.
bool make_asset_directory(const std::string& path); // Creates the real counterpart of a directory of assets, returns false if this isn't one.
std::vector<std::string> list_assets(const std::string& directory, bool directories); // The names in a directory, which may exist both here and as a real directory.
std::vector<std::string> glob_assets(const std::string& pattern, int options); // Takes the options of Poco::Glob and returns paths as it does.
