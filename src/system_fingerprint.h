/* system_fingerprint.h - header for functions that identify the computer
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
#include <utility>
#include <vector>
#include <angelscript.h>

std::string generate_system_fingerprint(const std::string& application_id);
std::string generate_system_fingerprint_legacy1(const std::string& application_id);
std::string generate_system_id(const std::string& application_id); // Empty if the system has no usable identifier.

// The steps between the facts about a system and the results above.
uint16_t fingerprint_sum(const std::string& bytes); // Adds the bytes as little endian numbers of 16 bits.
std::string fingerprint_encode(const std::string& text);
std::string fingerprint_combine(int memory, const std::string& processor, uint16_t processor_sum, uint16_t disk_sum, const std::string& application_id);
std::string fingerprint_combine_legacy1(std::pair<uint16_t, uint16_t> adapter_sums, uint16_t processor_sum, uint16_t disk_sum, const std::string& application_id);
std::string system_id_combine(const std::vector<std::string>& identifiers, const std::string& application_id);
std::string smbios_find_uuid(const std::string& table); // The 16 bytes of the UUID in an SMBIOS table, or an empty string.

void RegisterSystemFingerprintFunction(asIScriptEngine* engine);
