/* embedding.h - what the engine and library/nvgt_library.cpp need from each other when NVGT is built as a library for programs in other languages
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

#ifdef NVGT_LIBRARY
#include <string>

class asIScriptContext;
class asIScriptFunction;
class asIScriptModule;
struct SDL_SharedObject;

// Implemented by library/nvgt_library.cpp.
void library_report_exception(const std::string& text); // An exception that nothing caught. Can be called on any thread.
SDL_SharedObject* library_load_plugin(const std::string& file_name); // Looks for a plugin in the lib folder next to the library, returns null if it isn't there.

// Implemented by nvgt_angelscript.cpp.
void library_begin(); // The calling thread becomes the main one. The script engine must be configured.
int library_execute(asIScriptContext* ctx); // Executes a prepared context for the program, returns the result of asIScriptContext::Execute. Between script_thread_begin() and script_thread_end() if this isn't the main thread.
int library_call_depth(); // How many such calls the current thread is executing.
bool library_exit_pending(); // Whether a call on the current thread was ended by exit(). It is up to the outermost call to take the exit code.
int library_take_exit();
bool library_run(asIScriptFunction* func, bool& exited, int& retcode); // Runs a main function and all coroutines until they end.
int library_run_coroutines(); // Continues each coroutine once and returns how many there are.
asIScriptModule* library_build(const std::string& module_name, const std::string& section_name, const std::string* code); // Compiles a file, or the given code. The global variables aren't initialized yet. Errors are sent to the message callback of the engine.
void library_end_coroutines();
void library_release_contexts();
#endif
