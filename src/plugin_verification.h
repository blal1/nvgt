/* plugin_verification.h - header for verifying the libraries that a compiled program loads for its plugins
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
#include <string>
#include <vector>

namespace Poco { class BinaryReader; class BinaryWriter; }
struct SDL_SharedObject;

// A library that a program was compiled with. There can be more than one of these for a file name.
struct plugin_library {
	std::string file_name;
	std::string digest; // See library_digest.h.
	bool required; // Whether the program can't work without this file.
};
void write_plugin_libraries(Poco::BinaryWriter& bw, const std::vector<plugin_library>& libraries);
bool read_plugin_libraries(Poco::BinaryReader& br, std::vector<plugin_library>& libraries);
// Returns an empty string if the file can't be read.
std::string get_library_file_digest(const std::string& path);

#ifdef NVGT_STUB
// Verifies the libraries next to the program, without loading them. If all plugins are linked statically, none of the files has to exist, so pass false for need_files. From then on, plugins with one of these libraries can only be loaded from the verified file. On Windows the files can't be changed until release_verified_plugin_libraries is called, which should be done when all plugins are loaded.
bool verify_plugin_libraries(const std::vector<plugin_library>& libraries, bool need_files, std::string& error);
// Whether the library of a plugin must be loaded with load_verified_plugin_library.
bool is_plugin_library_verified(const std::string& file_name);
SDL_SharedObject* load_verified_plugin_library(const std::string& file_name, std::string& error);
void release_verified_plugin_libraries();
#endif
