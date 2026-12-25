/* nvgt_angelscript.h - Angelscript integration header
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
#include <angelscript.h>
#include <scriptarray.h>
#include <Poco/Format.h>

extern std::string g_compiled_basename;
extern CScriptArray* g_command_line_args;
extern std::string g_command_line;
extern std::vector<std::string> g_include_dirs;
extern std::vector<std::string> g_include_scripts;
extern int g_callback_mode_cli; // -1 = auto/config, 0 = force legacy main(), 1 = force SDL callbacks
std::string get_system_namespace(const std::string& system);

// Sends the messages that Angelscript writes on this thread to another function while such an object exists. The message callback of the engine belongs to all threads, so it can't be replaced for this.
class script_message_scope {
public:
	typedef void message_function(const asSMessageInfo* msg, void* param);
	script_message_scope(message_function* function, void* param);
	~script_message_scope() { end(); }
	script_message_scope(const script_message_scope&) = delete;
	script_message_scope& operator=(const script_message_scope&) = delete;
	void end(); // Does nothing if called again.
private:
	message_function* previous_function;
	void* previous_param;
	bool active;
};

void nvgt_line_callback(asIScriptContext* ctx, void* obj);
void end_nested_call(asIScriptContext* ctx, bool new_context); // Call this when done with a context used to call a script function from c++, new_context is false if it was the active one with its state pushed.
bool thread_exception_report(asIScriptContext* ctx); // Reports an exception that wasn't caught in a thread, returning true if thread_exception_end_program() must be called once the thread is done with the script engine.
void thread_exception_end_program();
bool main_thread_must_end(); // For the main thread to call while it waits for something: ends the script if another thread has failed or called exit(), and returns whether this has just happened.
void ShowAngelscriptMessages();
int PreconfigureEngine(asIScriptEngine* engine);
int ConfigureEngine(asIScriptEngine* engine);
void ConfigureEngineOptions(asIScriptEngine* engine);
int ExecuteScript(asIScriptEngine* engine, const std::string& scriptFile);
#ifndef NVGT_STUB
	int               CompileScript(asIScriptEngine* engine, const std::string& scriptFile);
	int SaveCompiledScript(asIScriptEngine* engine, unsigned char** output);
	int CompileExecutable(asIScriptEngine* engine, const std::string& scriptFile);
	void              InitializeDebugger(asIScriptEngine* engine);
#else
	int LoadCompiledScript(asIScriptEngine* engine, unsigned char* code, uint32_t size);
	int LoadCompiledExecutable(asIScriptEngine* engine);
#endif
int script_reload(CScriptArray* errors); // Compiles the script that is running again, which replaces the old version as soon as none of its code is being executed. Takes over a reference to errors.
asITypeInfo* get_array_type(const std::string& decl);
template <class T> inline CScriptArray* vector_to_scriptarray(const std::vector<T>& input, const std::string& array_type) {
	asITypeInfo* t = get_array_type(Poco::format("array<%s>", array_type));
	if (!t) return nullptr;
	CScriptArray* array = CScriptArray::Create(t, input.size());
	for (int i = 0; i < input.size(); i++)((T*)array->At(i))->operator=(input[i]);
	return array;
}

void RegisterUnsorted(asIScriptEngine* engine);
