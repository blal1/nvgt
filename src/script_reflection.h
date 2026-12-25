/* script_reflection.h - header for inspecting and changing classes and objects of scripts at run time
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

#include <angelscript.h>

void script_module_copy_globals(asIScriptModule* from, asIScriptModule* to); // Gives the variables of a new version of a module the values they have in the old one.
bool script_store_value(void* target, int target_type, void* value, int type_id); // Assigns a value to a property of an object or an element of an array, which must be of a compatible type. Numbers are converted. The type is 0 for a null handle.
void RegisterScriptReflection(asIScriptEngine* engine);
