/* script_permissions.h - limits what the code of a script module can use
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

class asIScriptEngine;
class asIScriptFunction;
class asIScriptModule;

// Everything that is registered between these two calls belongs to the plugin, which knows nothing of permissions.
void script_permissions_plugin_begin();
void script_permissions_plugin_end(const std::string& name);

bool script_permissions_limited(asIScriptModule* mod);
const uint32_t UNCLASSIFIED_PLUGIN_MASK = 0x40000000; // Belongs to no subsystem. Lets modules whose access mask was never chosen keep using plugins that don't choose a subsystem, as games may rely on this.
void script_permissions_enforce_mask(asIScriptModule* mod); // Lets the access mask of a module also count for bytecode, which must be called when a script chooses the mask.
void script_permissions_set(asIScriptModule* mod, const std::vector<std::string>& rules); // Throws if a rule means nothing.
void script_permissions_clear(asIScriptModule* mod);
std::vector<std::string> script_permissions_get(asIScriptModule* mod);
void script_permissions_copy(asIScriptModule* from, asIScriptModule* to);
// These write an error for each thing that isn't allowed to the message callback. They always succeed for a module without permissions.
bool script_permissions_check(asIScriptModule* mod);
bool script_permissions_check_mask(asIScriptModule* mod); // Whether code that wasn't compiled just now only uses what the access mask allows, or true if the mask was never chosen.
bool script_permissions_check(asIScriptModule* mod, const std::vector<asIScriptFunction*>& functions);
std::vector<asIScriptFunction*> script_module_get_code(asIScriptModule* mod); // Includes the functions that initialize global variables, which the module itself doesn't list.
int script_permissions_bind_imports(asIScriptModule* mod); // Binds all functions that the module imports, or the ones it is allowed to.
int script_module_bind_import(asIScriptModule* mod, unsigned int index, asIScriptFunction* func);
void RegisterScriptPermissions(asIScriptEngine* engine);
