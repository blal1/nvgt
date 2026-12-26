/* subscripting.h - angelscript subscripting implementation header and various scripting related routines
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

#include <atomic>
#include <string>
#include <angelscript.h>
#include "nvgt.h"

class CScriptArray;
class CScriptDictionary;

bool script_compiled();
void profiler_callback(asIScriptContext* ctx, void* obj);
extern std::atomic<int> g_gc_mode;
void prepare_profiler();
void garbage_collect_action();
extern asIScriptFunction* g_profiler_last_func;
extern int g_profiler_current_line;
extern const char* g_profiler_current_section;
std::string get_call_stack();
bool function_matches_signature(asIScriptFunction* func, asIScriptFunction* sig);
CScriptDictionary* script_call(asIScriptFunction* func, asIScriptObject* object, CScriptDictionary* args, CScriptArray* errors = nullptr, int max_statement_count = 0); // Takes over a reference to args and errors.
void script_message_callback(const asSMessageInfo* msg, void* param); // Adds errors of the compiler to a string[], or drops them if it is null.
void script_module_rebind_imports(const std::string& name, asIScriptModule* mod); // Lets all modules that use functions of the module with this name import them from another one.
void RegisterScriptstuff(asIScriptEngine* engine);
