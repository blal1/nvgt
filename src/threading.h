/* threading.h - registration function for threading related routines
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

class asIScriptContext;
class asIScriptEngine;

bool thread_is_main();
void thread_set_main(); // Makes the calling thread the main one.
// Anything that uses the script engine on another thread than the main one must be enclosed in the first 2 functions, so that the engine isn't destroyed under it. The thread that starts another one can call script_thread_begin() on its behalf. It returns false if the program is ending, then the engine must not be used.
bool script_thread_begin(bool nested = false); // If nested is true, the caller is already between the 2 functions and this always succeeds, so that a thread it starts can finish something.
void script_thread_end();
int script_thread_execute(asIScriptContext* ctx); // Executes a prepared context such that it is aborted when the program ends.
bool stop_script_threads(); // Called on the main thread before anything that belongs to the script is destroyed. Returns false if a thread is still busy, in which case nothing may be destroyed.
bool pause_script_threads(unsigned int ms); // Waits until no thread runs script code and then prevents it until resume_script_threads() is called. Returns false if this takes longer than the given time.
void resume_script_threads();
bool script_thread_wait(unsigned int ms); // Waits on the current thread, returning early when the program ends.
void script_thread_line_callback(asIScriptContext* ctx);
void RegisterThreading(asIScriptEngine* engine);
