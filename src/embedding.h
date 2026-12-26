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
#include <cstdint>
#include <string>
#include <vector>

class asIScriptContext;
class asIScriptFunction;
class asIScriptModule;
struct SDL_SharedObject;

// Implemented by library/nvgt_library.cpp.
void library_report_exception(const std::string& text); // An exception that nothing caught. Can be called on any thread.
SDL_SharedObject* library_load_plugin(const std::string& file_name); // Looks for a plugin in the lib folder next to the library, returns null if it isn't there.
void library_context_returned(asIScriptContext* ctx); // Nothing uses what this context has executed anymore. Can be called on any thread.

// Implemented by nvgt_angelscript.cpp.
void library_begin(); // The calling thread becomes the main one. The script engine must be configured.
int library_execute(asIScriptContext* ctx); // Executes a prepared context for the program, returns the result of asIScriptContext::Execute. Between script_thread_begin() and script_thread_end() if this isn't the main thread.
int library_call_depth(); // How many such calls the current thread is executing.
bool library_exit_pending(); // Whether a call on the current thread was ended by exit(). It is up to the outermost call to take the exit code.
int library_take_exit();
bool library_run(asIScriptFunction* func, bool& exited, int& retcode); // Runs a main function and all coroutines until they end.
int library_run_coroutines(); // Continues each coroutine once and returns how many there are.
bool library_uses_callbacks(asIScriptModule* mod); // Whether nvgt would run this script with app_iterate() rather than main().
// A script that is run with app_init(), app_iterate(), app_event() and app_quit(). There can only be one at a time. The functions that return a boolean tell whether it continues, otherwise app_quit() was called and retcode is set.
bool library_app_has_iterate(asIScriptModule* mod);
bool library_app_start(asIScriptModule* mod, int& retcode);
bool library_app_iterate(int& retcode, bool fail); // Processes events and calls app_iterate(), or ends the script with APP_FAILURE.
void library_app_pace(uint64_t frame_start); // Waits after an iteration as SDL_MAIN_CALLBACK_RATE demands.
void library_app_stop(int& retcode);
void library_app_abandon(); // Without calling anything in the script.
asIScriptModule* library_build(const std::string& module_name, const std::string& section_name, const std::string* code, const std::vector<std::string>* permissions, bool& refused); // Compiles a file, or the given code. The global variables aren't initialized yet. Errors are sent to the message callback of the engine. Permissions are null, or the rules of script_permissions_set. refused tells whether the script uses something that they don't allow.
void library_end_coroutines();
void library_release_contexts();

// Settings that a script can change must not remain for the next engine. library/nvgt_library.cpp keeps the original values of those that have functions or variables of their own.
void library_reset_input(); // input.cpp
void library_reset_profiler(); // scriptstuff.cpp
void library_reset_physics_materials(); // jolt.cpp
bool library_stop_garbage_collection(); // scriptstuff.cpp. Waits for the thread of garbage_collect_mode 3 and returns to mode 2. Returns false and changes nothing if the thread doesn't end.
unsigned int get_garbage_collect_auto_frequency();
bool set_garbage_collect_auto_frequency(unsigned int frequency);
bool get_ssl_verify_certificates(); // internet.cpp
void set_ssl_verify_certificates(bool verify);
extern bool g_speedhack_protection; // timestuff.cpp
extern uint64_t g_timer_default_accuracy;
#endif
