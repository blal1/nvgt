/* debug_adapter.h - header for the implementation of the Debug Adapter Protocol, with which editors debug scripts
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

#pragma once
#include <string>
#include <vector>
#include <angelscript.h>

#ifndef NVGT_STUB
class CDebugger;
// Begins to talk to an editor, over stdin and stdout if port is negative, otherwise by waiting for a connection from this computer on that port. Returns once the editor has asked for a script to be started, or false if it didn't or if the port can't be used. Script and args are only changed if script is empty.
bool debug_adapter_start(int port, std::string& script, std::vector<std::string>& args);
bool debug_adapter_active();
CDebugger* debug_adapter_create_debugger(asIScriptEngine* engine);
bool debug_adapter_configure(); // Lets the editor set breakpoints now that the script is compiled. Returns false if it ended the session instead.
void debug_adapter_compilation_failed(const std::string& messages);
void debug_adapter_main_begin(); // The global variables have been initialized and the main function is about to run.
void debug_adapter_main_end(); // Waits while another thread is paused, so that the program doesn't end under the user.
void debug_adapter_end(int retcode); // Can be called several times.
void debug_adapter_exception(asIScriptContext* ctx);
void debug_adapter_thread_end(); // The current thread doesn't execute script code any more.
void debug_adapter_modules_changed(); // Breakpoints may apply to code that has just been built or replaced.
#else // Compiled games can't be debugged.
inline void debug_adapter_thread_end() {}
inline void debug_adapter_modules_changed() {}
#endif
