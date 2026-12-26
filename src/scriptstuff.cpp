/* scriptstuff.cpp - angelscript subscripting implementation code and various scripting related routines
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

#define NOMINMAX
#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <system_error>
#include <thread>
#include <vector>
#ifdef _WIN32
	#include <windows.h>
#endif
#include <obfuscate.h>
#include <Poco/Util/Application.h>
#include <Poco/Exception.h>
#include <Poco/Format.h>
#include <Poco/Path.h>
#include <Poco/Thread.h>
#include <scriptany.h>
#include <scriptarray.h>
#include <scriptdictionary.h>
#include <scripthelper.h>
#include "last_error.h"
#include "datastreams.h"
#include "debug_adapter.h"
#include "nvgt.h"
#include "nvgt_angelscript.h"
#include "script_permissions.h"
#include "script_reflection.h"
#include "scriptstuff.h"
#include "timestuff.h"

// The seemingly pointless few lines of code that follow are just a bit of structure that can be used to aid in some types of debugging if needed. Extra code can be added temporarily in the line callback that sets any needed info in the g_debug_info string which can easily be read by a c debugger.
std::string g_debug_info;
void debug_callback(asIScriptContext* ctx, void* obj) {
}

std::atomic<int> g_gc_mode = 2;
static std::atomic<bool> g_gc_thread_running = false;
asQWORD g_gc_auto_full_time = ticks();
unsigned int g_gc_auto_frequency = 300000;
void garbage_collect(bool full = true) {
	if (!full && g_gc_mode < 3)
		g_script_engine->GarbageCollect(asGC_ONE_STEP | asGC_DETECT_GARBAGE);
	else if (full && g_gc_mode < 3)
		g_script_engine->GarbageCollect(asGC_FULL_CYCLE);
	else if (full && g_gc_mode == 3)
		g_gc_auto_full_time = 0;
}
void garbage_collect_action() {
	g_script_engine->GarbageCollect(asGC_ONE_STEP);
	if (ticks() - g_gc_auto_full_time > g_gc_auto_frequency) {
		g_script_engine->GarbageCollect(asGC_ONE_STEP);
		g_gc_auto_full_time = ticks();
	}
}
static void garbage_collect_thread() {
	Poco::Thread::sleep(10);
	do {
		while (g_gc_mode == 3) {
			Poco::Thread::sleep(5);
			garbage_collect_action();
		}
		asThreadCleanup();
		g_gc_thread_running = false;
	} while (g_gc_mode == 3 && !g_gc_thread_running.exchange(true)); // The mode may just have been set again while this thread still counted as running.
}
int get_garbage_collect_mode() {
	return g_gc_mode;
}
bool set_garbage_collect_mode(int m) {
	if (m < 1 || m > 3) {
		set_last_error(LAST_ERROR_INVALID_ARGUMENT, "the garbage collection mode must be from 1 to 3");
		return false;
	}
	g_gc_mode = m;
	if (m == 3 && !g_gc_thread_running.exchange(true)) {
		try {
			std::thread(garbage_collect_thread).detach();
		} catch (std::system_error& e) {
			g_gc_mode = 2;
			g_gc_thread_running = false;
			set_last_error(LAST_ERROR_UNKNOWN, e.what());
			return false;
		}
	}
	return true;
}
#ifdef NVGT_LIBRARY
bool library_stop_garbage_collection() {
	const int mode = g_gc_mode;
	g_gc_mode = 2;
	for (int i = 0; g_gc_thread_running; i++) {
		if (i == 1000) { // It is executing a destructor that doesn't end.
			set_garbage_collect_mode(mode);
			return false;
		}
		Poco::Thread::sleep(1);
	}
	return true;
}
#endif
unsigned int get_garbage_collect_auto_frequency() {
	return g_gc_auto_frequency;
}
bool set_garbage_collect_auto_frequency(unsigned int freq) {
	if (freq < 2000 || freq > 86400000) {
		set_last_error(LAST_ERROR_INVALID_ARGUMENT, "the frequency of the garbage collection must be from 2000 to 86400000 milliseconds");
		return false;
	}
	g_gc_auto_frequency = freq;
	return true;
}

std::map<asIScriptFunction*, std::chrono::high_resolution_clock::time_point> g_profiler_cache;
bool g_is_profiling;
std::chrono::high_resolution_clock::time_point g_profiler_ticks;
std::chrono::high_resolution_clock::time_point g_profiler_start = std::chrono::high_resolution_clock::now();
asIScriptFunction* g_profiler_last_func;
int g_profiler_current_line = 0;
const char* g_profiler_current_section = NULL;

void profiler_callback(asIScriptContext* ctx, void* obj) {
	if (!g_is_profiling) return;
	int col;
	g_profiler_current_line = ctx->GetLineNumber(0, &col, &g_profiler_current_section);
	/*
	const char* section;
	int line, col;
	line=ctx->GetLineNumber(0, &col, &section);
	char tmp[MAX_PATH];
	snprintf(tmp, MAX_PATH, "%s %d\r\n", section, line);
	FILE* f=fopen("debug.txt", "ab");
	fputs(tmp, f);
	fclose(f);
	*/
	auto t = std::chrono::high_resolution_clock::now();
	asIScriptFunction* sfunc = ctx->GetSystemFunction();
	asIScriptFunction* func = (sfunc != NULL ? sfunc : ctx->GetFunction());
	auto elapsed = t - g_profiler_ticks;
	g_profiler_ticks = t;
	if (func == g_profiler_last_func) {
		g_profiler_cache[func] += elapsed;;
		return;
	}
	if (g_profiler_last_func != NULL) {
		std::map<asIScriptFunction*, std::chrono::high_resolution_clock::time_point>::iterator it = g_profiler_cache.find(func);
		if (it == g_profiler_cache.end())
			g_profiler_cache[func] = std::chrono::high_resolution_clock::time_point(g_profiler_start + elapsed);
		else
			g_profiler_cache[func] += elapsed;
	}
	g_profiler_last_func = func;
}
void reset_profiler() {
	g_profiler_cache.clear();
	auto now = std::chrono::high_resolution_clock::now();
	g_profiler_ticks = now;
	g_profiler_start = now;
	g_profiler_last_func = NULL;
	prepare_profiler();
}
void prepare_profiler() {
	if (!g_is_profiling) return;
	asIScriptContext* ctx = asGetActiveContext();
	if (!ctx) return;
	g_profiler_last_func = ctx->GetFunction();
	g_profiler_cache[g_profiler_last_func] = g_profiler_start;
}
void start_profiling() {
	if (g_is_profiling) return;
	asIScriptContext* ctx = asGetActiveContext();
	if (!ctx) return;
	g_is_profiling = true;
	reset_profiler();
}
#ifdef NVGT_LIBRARY
void library_reset_profiler() { // It refers to functions of scripts that no longer exist.
	g_is_profiling = false;
	reset_profiler();
	g_profiler_current_section = nullptr;
}
#endif
void stop_profiling() {
	asIScriptContext* ctx = asGetActiveContext();
	if (!g_is_profiling || !ctx)
		return;
	g_is_profiling = false;
}
static bool profiler_results_sort(asIScriptFunction* f1, asIScriptFunction* f2) {
	return g_profiler_cache[f1] > g_profiler_cache[f2];
}
std::string generate_profile(bool reset = true) {
	if (g_profiler_cache.size() < 1) return "";
	std::vector<asIScriptFunction*> results;
	results.reserve(g_profiler_cache.size());
	for (auto const& i : g_profiler_cache)
		results.push_back(i.first);
	std::sort(results.begin(), results.end(), profiler_results_sort);
	int size = results.size();
	char tmp[128];
	unsigned int total_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - g_profiler_start).count();
	snprintf(tmp, 128, "total functions called: %d\r\ntotal execution time: %ums\r\n\r\n", size, total_ms);
	std::string output(tmp);
	for (int i = 0; i < size; i++) {
		char text[4096];
		if (!results[i]) continue;
		const char* decl = results[i]->GetDeclaration(true, true, true);
		float ms = std::chrono::duration_cast<std::chrono::milliseconds>(g_profiler_cache[results[i]] - g_profiler_start).count();
		float p = total_ms > 0 ? (ms / total_ms) * 100.0f : 0.0f;
		snprintf(text, 4096, "%s: %.0fms (%.3f%%)\r\n", decl, ms, p);
		output += text;
	}
	if (reset) reset_profiler();
	return output;
}

std::string get_call_stack_ctx(asIScriptContext* ctx) {
	uint32_t size = ctx->GetCallstackSize();
	char tmp[4096];
	snprintf(tmp, 4096, "Call stack size: %d\r\n\r\n", size);
	std::string stack = tmp;
	for (uint32_t i = 0; i < size; i++) {
		if (size > 100 && i == 50) { // Endless recursion would otherwise result in megabytes of text.
			snprintf(tmp, 4096, "(%u more calls)\r\n\r\n", size - 100);
			stack += tmp;
			i = size - 50;
		}
		const char* section = nullptr;
		int line = 0, col = 0;
		asIScriptFunction* func = ctx->GetFunction(i);
		if (func) { // There is none for the frame that separates a destructor or other nested call from the code it interrupted, and GetLineNumber would crash on it.
			line = ctx->GetLineNumber(i, &col, &section);
			const char* decl = func->GetDeclaration();
			if (!decl) decl = "(unknown)";
			if (!section) section = "(unknown)";
			snprintf(tmp, 4096, "Function: %s\r\nFile: %s\r\n", decl, section);
		} else {
			if (!section) section = "(unknown)";
			snprintf(tmp, 4096, "Function: (unknown)\r\nFile: %s\r\n", section);
		}
		stack += tmp;
		if (line) {
			snprintf(tmp, 4096, "Line: %d (%d)\r\n", line, col);
			stack += tmp;
		}
		stack += "\r\n";
	}
	return stack;
}
std::string get_call_stack() {
	return get_call_stack_ctx(asGetActiveContext());
}
int get_call_stack_size() {
	asIScriptContext* ctx = asGetActiveContext();
	return ctx->GetCallstackSize();
}
std::string get_script_current_function() {
	asIScriptContext* ctx = asGetActiveContext();
	asIScriptFunction* func = ctx->GetFunction();
	if (!func)
		return "";
	return func->GetDeclaration();
}
std::string get_script_current_file() {
	asIScriptContext* ctx = asGetActiveContext();
	const char* section = NULL;
	ctx->GetLineNumber(0, NULL, &section);
	if (section) return std::string(section);
	return "";
}
int get_script_current_line() {
	asIScriptContext* ctx = asGetActiveContext();
	return ctx->GetLineNumber();
}
std::string get_script_executable() {
	return Poco::Util::Application::instance().config().getString("application.path");
}
std::string get_script_path() {
	if (!script_compiled()) return g_scriptpath;
	return Poco::Path(get_script_executable()).makeAbsolute().makeParent().toString();
}
std::string get_function_signature(void* function, int type_id) {
	asIScriptContext* ctx = asGetActiveContext();
	if (!ctx) return "";
	asIScriptEngine* engine = ctx ? ctx->GetEngine() : g_script_engine;
	asITypeInfo* t = engine->GetTypeInfoById(type_id);
	asIScriptFunction* sig = t? t->GetFuncdefSignature() : nullptr;
	if (!sig) {
		ctx->SetException("not a function");
		return "";
	}
	if (type_id & asTYPEID_OBJHANDLE) {
		asIScriptFunction* handle = *(asIScriptFunction**)function;
		if (!handle) {
			ctx->SetException("null function handle");
			return "";
		}
		return handle->GetDeclaration();
	}
	else
		return sig->GetDeclaration();
}
bool script_compiled() {
	#ifdef NVGT_STUB
	return true;
	#else
	return false;
	#endif
}
void dump_angelscript_engine_configuration(datastream* output) {
	#ifndef NVGT_STUB
	if (!output || !output->get_ostr()) return;
	WriteConfigToStream(g_script_engine, *output->get_ostr());
	#endif
}
void script_assert(bool expr, const std::string& failtext = "") {
	if (!expr) throw Poco::AssertionViolationException(failtext);
}

void script_message_callback(const asSMessageInfo* msg, void* param) {
	if (!param)
		return;
	CScriptArray* messages = (CScriptArray*)param;
	const char* type = "ERROR: ";
	if (msg->type == asMSGTYPE_WARNING)
		type = "WARNING: ";
	else if (msg->type == asMSGTYPE_INFORMATION)
		type = "INFO: ";
	char buffer[8192];
	snprintf(buffer, 8192, "file: %s\r\nline: %d (%d)\r\n%s: %s\r\n\r\n", msg->section, msg->row, msg->col, type, msg->message);
	std::string buffer_str = buffer; // Damn it g++
	if (msg->type == asMSGTYPE_ERROR)
		messages->InsertLast(&buffer_str);
}
const uintptr_t SCRIPT_MODULE_STATEMENT_LIMIT_USERDATA = 0x4e565354; // Key for the default statement limit stored directly in a module's user data pointer, so that every script_module object for the same module sees the same value and it needs no cleanup.
struct script_function_call_data {
	int max_statement_count;
	int current_statement_count;
};
void script_function_line_callback(asIScriptContext* ctx, script_function_call_data* data);
const uintptr_t SCRIPT_FUNCTION_CALL_USERDATA = 0x4e565343; // Key for the script_function_call_data of the innermost script_function::call running on a context.
static bool dictionary_value_to_primitive(const CScriptDictionary::CIterator& k, int target_type_id, void* dst) {
	if (target_type_id == asTYPEID_BOOL) {
		bool b = false;
		if (k.GetValue(&b, asTYPEID_BOOL)) { *(bool*)dst = b; return true; }
		asINT64 v = 0;
		if (k.GetValue(v)) { *(bool*)dst = (v != 0); return true; }
		return false;
	}
	if (target_type_id == asTYPEID_FLOAT) {
		double d = 0.0;
		if (k.GetValue(d)) { *(float*)dst = static_cast<float>(d); return true; }
		asINT64 v = 0;
		if (k.GetValue(v)) { *(float*)dst = static_cast<float>(v); return true; }
		return false;
	}
	if (target_type_id == asTYPEID_DOUBLE) {
		double d = 0.0;
		if (k.GetValue(d)) { *(double*)dst = d; return true; }
		asINT64 v = 0;
		if (k.GetValue(v)) { *(double*)dst = static_cast<double>(v); return true; }
		return false;
	}
	asINT64 v = 0;
	bool got_int = k.GetValue(v);
	if (!got_int) {
		double d = 0.0;
		if (k.GetValue(d)) { v = static_cast<asINT64>(d); got_int = true; }
	}
	if (!got_int) return k.GetValue(dst, target_type_id);
	switch (target_type_id) {
		case asTYPEID_INT8: *(int8_t*)dst = static_cast<int8_t>(v); return true;
		case asTYPEID_INT16: *(int16_t*)dst = static_cast<int16_t>(v); return true;
		case asTYPEID_INT32: *(int32_t*)dst = static_cast<int32_t>(v); return true;
		case asTYPEID_INT64: *(asINT64*)dst = v; return true;
		case asTYPEID_UINT8: *(uint8_t*)dst = static_cast<uint8_t>(v); return true;
		case asTYPEID_UINT16: *(uint16_t*)dst = static_cast<uint16_t>(v); return true;
		case asTYPEID_UINT32: *(uint32_t*)dst = static_cast<uint32_t>(v); return true;
		case asTYPEID_UINT64: *(asQWORD*)dst = static_cast<asQWORD>(v); return true;
		default: {
			// Enum primitive types
			int sz = g_script_engine->GetSizeOfPrimitiveType(target_type_id);
			if (sz == 1) { *(int8_t*)dst = static_cast<int8_t>(v); return true; }
			if (sz == 2) { *(int16_t*)dst = static_cast<int16_t>(v); return true; }
			if (sz == 4) { *(int32_t*)dst = static_cast<int32_t>(v); return true; }
			if (sz == 8) { *(asINT64*)dst = v; return true; }
			return false;
		}
	}
}
static void dictionary_set_value_widened(CScriptDictionary* dict, const std::string& key, const void* val, int type_id) {
	// A dictionary only gives back the int64, double, and bool primitives, so narrower numbers are widened.
	switch (type_id) {
		case asTYPEID_BOOL: dict->Set(key, const_cast<void*>(val), asTYPEID_BOOL); break;
		case asTYPEID_INT8: dict->Set(key, asINT64(*(const int8_t*)val)); break;
		case asTYPEID_INT16: dict->Set(key, asINT64(*(const int16_t*)val)); break;
		case asTYPEID_INT32: dict->Set(key, asINT64(*(const int32_t*)val)); break;
		case asTYPEID_INT64: dict->Set(key, *(const asINT64*)val); break;
		case asTYPEID_UINT8: dict->Set(key, asINT64(*(const uint8_t*)val)); break;
		case asTYPEID_UINT16: dict->Set(key, asINT64(*(const uint16_t*)val)); break;
		case asTYPEID_UINT32: dict->Set(key, asINT64(*(const uint32_t*)val)); break;
		case asTYPEID_UINT64: dict->Set(key, asINT64(*(const asQWORD*)val)); break;
		case asTYPEID_FLOAT: dict->Set(key, double(*(const float*)val)); break;
		case asTYPEID_DOUBLE: dict->Set(key, *(const double*)val); break;
		default:
			if (!(type_id & asTYPEID_MASK_OBJECT)) {
				int sz = g_script_engine->GetSizeOfPrimitiveType(type_id);
				if (sz == 1) { dict->Set(key, asINT64(*(const int8_t*)val)); break; }
				if (sz == 2) { dict->Set(key, asINT64(*(const int16_t*)val)); break; }
				if (sz == 4) { dict->Set(key, asINT64(*(const int32_t*)val)); break; }
				if (sz == 8) { dict->Set(key, *(const asINT64*)val); break; }
			}
			dict->Set(key, const_cast<void*>(val), type_id);
			break;
	}
}
CScriptDictionary* script_call(asIScriptFunction* func, asIScriptObject* object, CScriptDictionary* args, CScriptArray* errors, int max_statement_count) {
	const unsigned int error_count = last_error_count();
	int failure_code = LAST_ERROR_INVALID_ARGUMENT;
	std::string failure_reason = "";
	std::string callstack1 = "";
	std::string callstack2 = "";
	struct out_param_info {
		uint32_t index;
		int type_id;
		bool is_object;
	};
	std::vector<asQWORD> ref_storage(func->GetParamCount(), 0);
	std::vector<out_param_info> out_params;
	script_message_scope messages(script_message_callback, errors);
	if (max_statement_count == 0 && func->GetModule()) max_statement_count = (int)(uintptr_t)func->GetModule()->GetUserData(SCRIPT_MODULE_STATEMENT_LIMIT_USERDATA); // 0 means use the default of the function's module, whereas a negative value means no limit.
	script_function_call_data call_data {max_statement_count, 0};
	asIScriptContext* ACtx = asGetActiveContext();
	bool new_context = ACtx == NULL || ACtx->PushState() < 0;
	asIScriptContext* ctx = (new_context ? g_script_engine->RequestContext() : ACtx);
	if (!ctx) {
		failure_reason = "ERROR: Failed to acquire context.";
		failure_code = LAST_ERROR_UNKNOWN;
		goto failure;
	}
	if (ctx->Prepare(func) < 0) {
		failure_reason = "ERROR: Failed to prepare context.";
		failure_code = LAST_ERROR_UNKNOWN;
		goto failure;
	}
	if (object && ctx->SetObject(object) < 0) {
		failure_reason = "ERROR: Failed to set the object to call the method on.";
		goto failure;
	}
	int arg_index;
	arg_index = 1;
	while (args && args->GetSize() > 0) {
		int arg_type_id;
		asDWORD arg_tmods;
		CScriptDictionary::CIterator k = args->find(std::to_string(arg_index));
		if (k == args->end()) break;
		if (func->GetParam(arg_index - 1, &arg_type_id, &arg_tmods) < 0) {
			/*
			failure_reason="ERROR: Trying to pass too many arguments.";
			goto failure;
			*/
			break;
		}
		void* arg_value = ctx->GetAddressOfArg(arg_index - 1);
		if (!arg_value) {
			failure_reason = "ERROR: Trying to pass too many arguments.";
			goto failure;
		}
		if ((arg_type_id & asTYPEID_MASK_OBJECT)) {
			int value_type_id = k.GetTypeId();
			const void* o = k.GetAddressOfValue();
			void* obj = (value_type_id & asTYPEID_OBJHANDLE)? *(void**)o : (void*)o;
			asITypeInfo* value_type = g_script_engine->GetTypeInfoById(value_type_id);
			asITypeInfo* arg_type = g_script_engine->GetTypeInfoById(arg_type_id);
			bool compatible = value_type && arg_type && (value_type == arg_type || value_type->DerivesFrom(arg_type) || value_type->Implements(arg_type));
			if (!compatible || (!obj && !(arg_type_id & asTYPEID_OBJHANDLE))) {
				failure_reason = "ERROR: Type mismatch for parameter ";
				failure_reason += std::to_string(arg_index);
				goto failure;
			}
			ctx->SetArgObject(arg_index - 1, obj);
			if (arg_tmods & asTM_OUTREF)
				out_params.push_back({static_cast<uint32_t>(arg_index - 1), arg_type_id, true});
		} else if (arg_tmods & asTM_INOUTREF) {
			void* slot = &ref_storage[arg_index - 1];
			ref_storage[arg_index - 1] = 0;
			if ((arg_tmods & asTM_INREF) && !dictionary_value_to_primitive(k, arg_type_id, slot)) {
				failure_reason = "ERROR: Type mismatch for parameter ";
				failure_reason += std::to_string(arg_index);
				goto failure;
			}
			if (ctx->SetArgAddress(arg_index - 1, slot) < 0) {
				failure_reason = "ERROR: Failed to set reference parameter ";
				failure_reason += std::to_string(arg_index);
				goto failure;
			}
			if (arg_tmods & asTM_OUTREF)
				out_params.push_back({static_cast<uint32_t>(arg_index - 1), arg_type_id, false});
		} else {
			asQWORD prim_val = 0;
			if (!dictionary_value_to_primitive(k, arg_type_id, &prim_val)) {
				failure_reason = "ERROR: Type mismatch for parameter ";
				failure_reason += std::to_string(arg_index);
				goto failure;
			}
			int sz = g_script_engine->GetSizeOfPrimitiveType(arg_type_id);
			if (arg_type_id == asTYPEID_FLOAT) ctx->SetArgFloat(arg_index - 1, *(float*)&prim_val);
			else if (arg_type_id == asTYPEID_DOUBLE) ctx->SetArgDouble(arg_index - 1, *(double*)&prim_val);
			else if (sz == 1) ctx->SetArgByte(arg_index - 1, *(uint8_t*)&prim_val);
			else if (sz == 2) ctx->SetArgWord(arg_index - 1, *(uint16_t*)&prim_val);
			else if (sz == 4) ctx->SetArgDWord(arg_index - 1, *(uint32_t*)&prim_val);
			else if (sz == 8) ctx->SetArgQWord(arg_index - 1, prim_val);
			else {
				failure_reason = "ERROR: Type mismatch for parameter ";
				failure_reason += std::to_string(arg_index);
				goto failure;
			}
		}
		arg_index += 1;
	}
	call_data.current_statement_count = 0;
	script_function_call_data* outer_call; // Set if this call was made from within another one on the same context, whose limit applies again afterwards.
	outer_call = (script_function_call_data*)ctx->SetUserData(&call_data, SCRIPT_FUNCTION_CALL_USERDATA);
	ctx->SetLineCallback(asFUNCTION(script_function_line_callback), &call_data, asCALL_CDECL);
	int xr;
	do xr = ctx->Execute();
	while (xr == asEXECUTION_SUSPENDED); // Such as when the function yields, there is nothing to wait for here.
	if (outer_call) ctx->SetLineCallback(asFUNCTION(script_function_line_callback), outer_call, asCALL_CDECL);
	else ctx->SetLineCallback(asFUNCTION(nvgt_line_callback), NULL, asCALL_CDECL);
	ctx->SetUserData(outer_call, SCRIPT_FUNCTION_CALL_USERDATA);
	if (xr != asEXECUTION_FINISHED) {
		if (xr == asEXECUTION_EXCEPTION) {
			char msg[4096];
			const char* section = nullptr;
			int col;
			const char* decl = ctx->GetExceptionFunction()->GetDeclaration();
			const char* exc = ctx->GetExceptionString();
			int line = ctx->GetExceptionLineNumber(&col, &section);
			snprintf(msg, 4096, "Exception: %s in %s %s at line %d, %d", exc, section ? section : "(unknown)", decl, line, col);
			failure_reason = msg;
			const last_error cause = peek_last_error();
			failure_code = last_error_count() != error_count && cause.text == exc ? cause.code : LAST_ERROR_UNKNOWN; // The function of NVGT that threw it has given a code.
		} else if (call_data.max_statement_count > 0 && call_data.current_statement_count > call_data.max_statement_count) {
			char msg[128];
			snprintf(msg, 128, "maximum statement count of %d exceeded", call_data.max_statement_count);
			failure_reason = msg;
			failure_code = LAST_ERROR_TIMEOUT;
		}
		callstack1 = get_call_stack_ctx(ctx);
		if (ctx != ACtx)
			callstack2 = get_call_stack_ctx(ACtx);
		goto failure;
	}
	if (args) {
		std::vector<std::string> keys_to_delete;
		for (auto it = args->begin(); it != args->end(); ++it) {
			const std::string& key = it.GetKey();
			bool keep_object_out = false;
			for (const auto& op : out_params) {
				if (op.is_object && key == std::to_string(op.index + 1)) {
					keep_object_out = true;
					break;
				}
			}
			if (!keep_object_out) keys_to_delete.push_back(key);
		}
		for (const auto& key : keys_to_delete) args->Delete(key);
		for (const auto& op : out_params) {
			if (!op.is_object)
				dictionary_set_value_widened(args, std::to_string(op.index + 1), &ref_storage[op.index], op.type_id);
		}
	}
	int ret_type_id;
	ret_type_id = func->GetReturnTypeId();
	if (ret_type_id != asTYPEID_VOID) {
		void* ret = ctx->GetAddressOfReturnValue();
		if (ret && !args)
			args = CScriptDictionary::Create(g_script_engine);
		if (args && ret)
			dictionary_set_value_widened(args, "0", ret, ret_type_id);
	}
	end_nested_call(ctx, new_context);
	messages.end();
	if (errors)
		errors->Release();
	return args;
failure:
	if (!failure_reason.empty()) set_last_error(failure_code, std::string(func->GetName()) + ": " + (failure_reason.starts_with("ERROR: ") ? failure_reason.substr(7) : failure_reason));
	if (errors != NULL && failure_reason != "") {
		errors->InsertLast(&failure_reason);
		errors->InsertLast(&callstack1);
		errors->InsertLast(&callstack2);
	}
	if (ctx) {
		end_nested_call(ctx, new_context);
	}
	if (args) {
		args->DeleteAll();
		args->Release();
		args = NULL;
	}
	messages.end();
	if (errors)
		errors->Release();
	return NULL;
}
CScriptDictionary* script_function_call(asIScriptFunction* func, CScriptDictionary* args, CScriptArray* errors, int max_statement_count) {
	return script_call(func, nullptr, args, errors, max_statement_count);
}
bool function_matches_signature(asIScriptFunction* func, asIScriptFunction* sig) {
	asDWORD func_flags, sig_flags;
	if (func->GetObjectType() || func->GetReturnTypeId(&func_flags) != sig->GetReturnTypeId(&sig_flags) || func_flags != sig_flags || func->GetParamCount() != sig->GetParamCount()) return false;
	for (uint32_t i = 0; i < func->GetParamCount(); i++) {
		int func_type, sig_type;
		if (func->GetParam(i, &func_type, &func_flags) < 0 || sig->GetParam(i, &sig_type, &sig_flags) < 0 || func_type != sig_type || func_flags != sig_flags) return false;
	}
	return true;
}
bool script_function_retrieve(asIScriptFunction* func, asIScriptFunction** out_func, int type_id) {
	asITypeInfo* ti = g_script_engine->GetTypeInfoById(type_id);
	asIScriptFunction* sig = ti? ti->GetFuncdefSignature() : nullptr;
	if ((type_id & asTYPEID_OBJHANDLE) && sig && function_matches_signature(func, sig)) {
		*out_func = func;
		func->AddRef();
		return true;
	}
	set_last_error(LAST_ERROR_INVALID_ARGUMENT, std::string(func->GetName()) + ": the handle is for functions with another signature");
	return false;
}
int script_function_get_line(asIScriptFunction* func) {
	const char* section = nullptr;
	int row, col;
	if (!func || func->GetDeclaredAt(&section, &row, &col) < 0) return -1;
	return row;
}
std::string script_function_get_decl(asIScriptFunction* func, bool include_object_name = true, bool include_namespace = true, bool include_param_names = false) {
	if (!func) return "";
	return std::string(func->GetDeclaration(include_object_name, include_namespace, include_param_names));
}
std::string script_function_get_decl_property(asIScriptFunction* func) { return script_function_get_decl(func); }
std::string script_function_get_name(asIScriptFunction* func) {
	if (!func) return "";
	return std::string(func->GetName());
}
std::string script_function_get_namespace(asIScriptFunction* func) {
	if (!func) return "";
	return std::string(func->GetNamespace());
}
std::string script_function_get_declared_at(asIScriptFunction* func, int* row, int* col) {
	const char* script = nullptr;
	if (!func || func->GetDeclaredAt(&script, row, col) < 0 || !script) return "";
	return std::string(script);
}
std::string script_function_get_script_property(asIScriptFunction* func) {
	const char* script = nullptr;
	int row, col;
	if (!func || func->GetDeclaredAt(&script, &row, &col) < 0 || !script) return "";
	return std::string(script);
}
void script_function_line_callback(asIScriptContext* ctx, script_function_call_data* data) {
	nvgt_line_callback(ctx, NULL);
	if (data->max_statement_count < 1 || ctx->GetState() != asEXECUTION_ACTIVE) return;
	data->current_statement_count += 1;
	if (data->current_statement_count > data->max_statement_count)
		ctx->Abort(); // A suspended context could be neither cleaned up nor used again.
	return;
}
class script_module_bytecode_stream : public asIBinaryStream {
	std::string data;
	int cursor;
public:
	script_module_bytecode_stream(const std::string& code = "") : data(code), cursor(0) {}
	void set(const std::string& code) {
		data = code;
		cursor = 0;
	}
	std::string get() {
		return data;
	}
	int Write(const void* ptr, uint32_t size) {
		data.append((char*)ptr, size);
		return size;
	}
	int Read(void* ptr, uint32_t size) {
		if (cursor >= data.size()) return -1;
		uint32_t available = static_cast<uint32_t>(data.size() - cursor);
		uint32_t to_copy = size < available ? size : available;
		memcpy(ptr, data.data() + cursor, to_copy);
		cursor += to_copy;
		return to_copy;
	}
};
// The module of the game itself, or one with a function on the current call stack, can't be destroyed without pulling the code away under the feet of whatever is executing it.
static bool script_module_is_running(asIScriptModule* mod) {
	#ifdef NVGT_LIBRARY
	if (strncmp(mod->GetName(), "nvgt_game:", 10) == 0) return true; // The program decides when its scripts are released.
	#endif
	if (strcmp(mod->GetName(), "nvgt_game") == 0) return true;
	asIScriptContext* ctx = asGetActiveContext();
	for (uint32_t i = 0; ctx && i < ctx->GetCallstackSize(); i++) {
		asIScriptFunction* func = ctx->GetFunction(i);
		if (func && func->GetModule() == mod) return true;
	}
	return false;
}
const uintptr_t SCRIPT_MODULE_SECTIONS_USERDATA = 0x4e565355; // Key for the sections added to a module since it was last built.
struct script_module_section {
	std::string name, code;
	int line_offset;
};
typedef std::vector<script_module_section> script_module_sections;
// Removes the code from a module if it uses something that isn't allowed, so that nothing can call it.
static int script_module_check(asIScriptModule* mod, int result, bool compiled) {
	if (result < 0 || script_permissions_check(mod) && (compiled || script_permissions_check_mask(mod))) return result;
	script_message_scope messages(script_message_callback, nullptr);
	set_last_error(LAST_ERROR_ACCESS_DENIED, "the module " + std::string(mod->GetName()) + " uses something that its permissions don't allow");
	script_module_bytecode_stream nothing;
	mod->LoadByteCode(&nothing); // Unlike Build, this also works without the compiler. It fails, but only after it has emptied the module.
	return asERROR;
}
const uintptr_t SCRIPT_MODULE_IMPORTS_USERDATA = 0x4e565357; // Key for the functions that were bound to the imports of a module, as Angelscript doesn't tell which ones they are.
struct script_module_import {
	std::string module_name, decl;
};
typedef std::map<uint32_t, script_module_import> script_module_imports;
static void script_module_imports_cleanup(asIScriptModule* mod) { delete (script_module_imports*)mod->SetUserData(nullptr, SCRIPT_MODULE_IMPORTS_USERDATA); }
int script_module_bind_import(asIScriptModule* mod, uint32_t index, asIScriptFunction* func) {
	int result = mod->BindImportedFunction(index, func);
	if (result < 0) return result;
	script_module_imports* imports = (script_module_imports*)mod->GetUserData(SCRIPT_MODULE_IMPORTS_USERDATA);
	if (!imports) mod->SetUserData(imports = new script_module_imports, SCRIPT_MODULE_IMPORTS_USERDATA);
	(*imports)[index] = {func->GetModuleName() ? func->GetModuleName() : "", func->GetDeclaration(true, true)};
	return result;
}
void script_module_rebind_imports(const std::string& name, asIScriptModule* mod) {
	for (uint32_t i = 0; i < g_script_engine->GetModuleCount(); i++) {
		asIScriptModule* user = g_script_engine->GetModuleByIndex(i);
		script_module_imports* imports = (script_module_imports*)user->GetUserData(SCRIPT_MODULE_IMPORTS_USERDATA);
		if (!imports) continue;
		for (const auto& import : *imports) {
			if (import.second.module_name != name) continue;
			asIScriptFunction* func = mod->GetFunctionByDecl(import.second.decl.c_str());
			if (!func || user->BindImportedFunction(import.first, func) < 0) user->UnbindImportedFunction(import.first); // Calling it is an exception then.
		}
	}
}
static void script_module_sections_cleanup(asIScriptModule* mod) { delete (script_module_sections*)mod->GetUserData(SCRIPT_MODULE_SECTIONS_USERDATA); }
class script_module {
	std::string mod_name;
	// Records why something was not done, and returns the same result. The code of Angelscript only counts if it says more than the given one.
	int fail(int result, int code, const std::string& reason) const {
		if (result == asNOT_SUPPORTED) code = LAST_ERROR_NOT_SUPPORTED;
		else if (result == asOUT_OF_MEMORY) code = LAST_ERROR_OUT_OF_MEMORY;
		else if (result == asBUILD_IN_PROGRESS || result == asMODULE_IS_IN_USE) code = LAST_ERROR_IN_USE;
		else if (result == asINVALID_DECLARATION) code = LAST_ERROR_INVALID_ARGUMENT;
		set_last_error(code, "the module " + mod_name + ": " + reason);
		return result;
	}
	// For code that can't be compiled or loaded. If it isn't allowed, script_module_check has already recorded that.
	int fail_code(int result, unsigned int errors, const std::string& reason) const { return result < 0 && last_error_count() == errors ? fail(result, LAST_ERROR_INVALID_DATA, reason + ", Angelscript error " + std::to_string(result)) : result; }
	int fail_globals(int result, unsigned int errors) const {
		if (result >= 0) return result;
		const last_error cause = peek_last_error(); // The exception of a function of NVGT, or nothing if the script itself is wrong.
		return fail(result, last_error_count() == errors ? LAST_ERROR_UNKNOWN : cause.code, "the global variables can't be initialized" + (last_error_count() == errors ? "" : ", " + cause.text));
	}
	bool check_index(uint32_t index, uint32_t count, const char* what) const {
		if (index < count) return true;
		fail(asINVALID_ARG, LAST_ERROR_INVALID_ARGUMENT, std::string("there is no ") + what + " " + std::to_string(index));
		return false;
	}
	template <class T> T* found(T* result, const char* what, const std::string& name) const {
		if (!result) fail(asERROR, LAST_ERROR_NOT_FOUND, std::string("there is no ") + what + " " + name);
		return result;
	}
	int found_index(int result, const char* what, const std::string& name) const { return result < 0 ? fail(result, LAST_ERROR_NOT_FOUND, std::string("there is no ") + what + " " + name) : result; }
	// The sections are only given to Angelscript when the module is built, as reload() builds them in another module.
	static int build_sections(asIScriptModule* source, asIScriptModule* mod) {
		script_module_sections* sections = (script_module_sections*)source->SetUserData(nullptr, SCRIPT_MODULE_SECTIONS_USERDATA);
		if (sections) {
			for (const script_module_section& s : *sections) mod->AddScriptSection(s.name.c_str(), s.code.c_str(), s.code.size(), s.line_offset);
			delete sections;
		}
		script_module_imports_cleanup(mod);
		return script_module_check(mod, mod->Build(), true);
	}
	asIScriptModule* get_mod() { return g_script_engine->GetModule(mod_name.c_str(), asGM_ONLY_IF_EXISTS); }
	int RefCount;
	bool exists;
public:
	script_module(asIScriptModule* module, bool e) {
		mod_name = module->GetName();
		exists = e;
		RefCount = 1;
	}
	void AddRef() {
		asAtomicInc(RefCount);
	}
	void Release() {
		if (asAtomicDec(RefCount) < 1)
			delete this;
	}
	int add_section(const std::string& name, const std::string& code, int line_offset = 0) {
		if (!get_mod())
			return asNO_MODULE;
		if (strstr(asGetLibraryOptions(), "AS_NO_COMPILER")) return fail(asNOT_SUPPORTED, LAST_ERROR_NOT_SUPPORTED, "this version of NVGT can't compile code");
		script_module_sections* sections = (script_module_sections*)get_mod()->GetUserData(SCRIPT_MODULE_SECTIONS_USERDATA);
		if (!sections) get_mod()->SetUserData(sections = new script_module_sections, SCRIPT_MODULE_SECTIONS_USERDATA);
		sections->push_back({name, code, line_offset});
		return asSUCCESS;
	}
	int build(CScriptArray* errors) {
		if (!get_mod())
			return asNO_MODULE;
		script_message_scope messages(script_message_callback, errors);
		const unsigned int error_count = last_error_count();
		int result = build_sections(get_mod(), get_mod());
		debug_adapter_modules_changed();
		messages.end();
		fail_code(result, error_count, "it can't be compiled");
		if (errors)
			errors->Release();
		return result;
	}
	int reload(CScriptArray* errors) {
		asIScriptModule* old = get_mod();
		int result = !old ? asNO_MODULE : old->GetUserData(SCRIPT_MODULE_SECTIONS_USERDATA) ? asSUCCESS : asINVALID_ARG;
		bool running = old && script_module_is_running(old);
		if (result < 0 || running) {
			std::string err = "ERROR: there is no code to load, use add_section first";
			if (errors) {
				if (result == asINVALID_ARG) errors->InsertLast(&err);
				errors->Release();
			}
			if (result == asINVALID_ARG && !running) fail(result, LAST_ERROR_INVALID_STATE, "there is no code to load, use add_section first");
			if (running) throw Poco::IllegalStateException("can't reload a module that is running");
			return result;
		}
		asIScriptModule* mod = g_script_engine->GetModule((mod_name + " (reloading)").c_str(), asGM_ALWAYS_CREATE);
		uint32_t mask = old->SetAccessMask(0);
		old->SetAccessMask(mask);
		mod->SetAccessMask(mask);
		script_permissions_copy(old, mod);
		mod->SetUserData(old->GetUserData(SCRIPT_MODULE_STATEMENT_LIMIT_USERDATA), SCRIPT_MODULE_STATEMENT_LIMIT_USERDATA);
		script_message_scope messages(script_message_callback, errors);
		const unsigned int error_count = last_error_count();
		result = fail_code(build_sections(old, mod), error_count, "the new code can't be compiled");
		if (result >= 0) {
			script_permissions_bind_imports(mod); // The initial values of variables can depend on them.
			asIScriptContext* ctx = g_script_engine->RequestContext();
			const unsigned int init_errors = last_error_count();
			result = fail_globals(ctx ? mod->ResetGlobalVars(ctx) : asERROR, init_errors);
			if (ctx) {
				ctx->Unprepare();
				g_script_engine->ReturnContext(ctx);
			}
		}
		messages.end();
		if (errors) errors->Release();
		if (result < 0) {
			mod->Discard();
			return result;
		}
		script_module_copy_globals(old, mod);
		old->Discard();
		mod->SetName(mod_name.c_str());
		debug_adapter_modules_changed();
		return result;
	}
	std::string get_bytecode(bool release) {
		if (!get_mod()) return "";
		script_module_bytecode_stream b;
		const int result = get_mod()->SaveByteCode(&b, release);
		if (result < 0) {
			fail(result, LAST_ERROR_INVALID_STATE, "it has no bytecode, as it wasn't built");
			return "";
		}
		return b.get();
	}
	int set_bytecode(const std::string& code, bool* release = NULL, CScriptArray* errors = NULL) {
		if (!get_mod()) {
			if (errors)
				errors->Release();
			return asNO_MODULE;
		}
		script_message_scope messages(script_message_callback, errors);
		script_module_imports_cleanup(get_mod());
		script_module_bytecode_stream b(code);
		const unsigned int error_count = last_error_count();
		int ret = fail_code(script_module_check(get_mod(), get_mod()->LoadByteCode(&b, release), false), error_count, "the bytecode can't be loaded");
		debug_adapter_modules_changed();
		messages.end();
		if (errors)
			errors->Release();
		return ret;
	}
	int reset_globals(CScriptArray* errors) {
		if (!get_mod()) {
			if (errors)
				errors->Release();
			return asNO_MODULE;
		}
		script_message_scope messages(script_message_callback, errors);
		asIScriptContext* ctx = g_script_engine->RequestContext();
		if (!ctx) {
			std::string err = "ERROR: failed to acquire context";
			if (errors)
				errors->InsertLast(&err);
			messages.end();
			if (errors)
				errors->Release();
			return fail(asERROR, LAST_ERROR_UNKNOWN, "failed to acquire context");
		}
		const unsigned int error_count = last_error_count();
		int result = fail_globals(get_mod()->ResetGlobalVars(ctx), error_count);
		messages.end();
		if (ctx) {
			ctx->Unprepare();
			g_script_engine->ReturnContext(ctx);
		}
		if (errors)
			errors->Release();
		return result;
	}
	int bind_all_imported_functions() {
		if (!get_mod())
			return asNO_MODULE;
		const int result = script_permissions_bind_imports(get_mod());
		return result < 0 ? fail(result, LAST_ERROR_NOT_FOUND, "not all imported functions exist and are allowed") : result;
	}
	int bind_imported_function(uint32_t index, asIScriptFunction* func) {
		if (!get_mod())
			return asNO_MODULE;
		if (!func)
			return fail(asNO_FUNCTION, LAST_ERROR_INVALID_ARGUMENT, "no function was given");
		if (!check_index(index, get_mod()->GetImportedFunctionCount(), "imported function"))
			return asNO_FUNCTION;
		const int result = script_module_bind_import(get_mod(), index, func);
		return result < 0 ? fail(result, LAST_ERROR_INVALID_ARGUMENT, std::string(func->GetName()) + " has another signature than the imported function") : result;
	}
	asIScriptFunction* compile_function(const std::string& section_name, const std::string& code, CScriptArray* errors, bool add_to_module = false, uint32_t line_offset = 0) {
		if (!get_mod()) {
			if (errors) errors->Release();
			return NULL;
		}
		script_message_scope messages(script_message_callback, errors);
		asIScriptFunction* out_ptr;
		const unsigned int error_count = last_error_count();
		int result = get_mod()->CompileFunction(section_name.c_str(), code.c_str(), line_offset, (add_to_module ? asCOMP_ADD_TO_MODULE : 0), &out_ptr);
		if (result >= 0 && !script_permissions_check(get_mod(), {out_ptr})) {
			if (add_to_module) get_mod()->RemoveFunction(out_ptr);
			out_ptr->Release();
			result = fail(asERROR, LAST_ERROR_ACCESS_DENIED, "the function uses something that the permissions don't allow");
		}
		messages.end();
		if (result < 0) {
			fail_code(result, error_count, "the function can't be compiled");
			if (errors) errors->Release();
			return NULL;
		}
		if (errors) errors->Release();
		return out_ptr;
	}
	int compile_global(const std::string& section_name, const std::string& code, CScriptArray* errors, uint32_t line_offset = 0) {
		if (!get_mod()) {
			if (errors) errors->Release();
			return asNO_MODULE;
		}
		script_message_scope messages(script_message_callback, errors);
		asIScriptModule* mod = get_mod();
		uint32_t count = mod->GetGlobalVarCount();
		std::vector<asIScriptFunction*> known, added;
		if (script_permissions_limited(mod)) known = script_module_get_code(mod);
		const unsigned int error_count = last_error_count();
		int result = mod->CompileGlobalVar(section_name.c_str(), code.c_str(), line_offset);
		if (result >= 0 && script_permissions_limited(mod)) {
			for (asIScriptFunction* func : script_module_get_code(mod)) {
				if (std::find(known.begin(), known.end(), func) == known.end()) added.push_back(func);
			}
			if (!script_permissions_check(mod, added)) {
				while (mod->GetGlobalVarCount() > count) mod->RemoveGlobalVar(mod->GetGlobalVarCount() - 1);
				result = fail(asERROR, LAST_ERROR_ACCESS_DENIED, "the variable uses something that the permissions don't allow");
			}
		}
		messages.end();
		if (errors) errors->Release();
		return fail_code(result, error_count, "the variable can't be compiled");
	}
	uint32_t get_max_statement_count() {
		if (!get_mod()) return 0;
		return (uint32_t)(uintptr_t)get_mod()->GetUserData(SCRIPT_MODULE_STATEMENT_LIMIT_USERDATA);
	}
	void set_max_statement_count(uint32_t count) {
		if (get_mod()) get_mod()->SetUserData((void*)(uintptr_t)count, SCRIPT_MODULE_STATEMENT_LIMIT_USERDATA);
	}
	void discard() {
		if (!get_mod()) return;
		if (script_module_is_running(get_mod())) throw Poco::IllegalStateException("can't discard a module that is running");
		get_mod()->Discard();
	}
	uint32_t get_function_count() {
		if (!get_mod()) return 0;
		return get_mod()->GetFunctionCount();
	}
	uint32_t get_global_count() {
		if (!get_mod()) return 0;
		return get_mod()->GetGlobalVarCount();
	}
	uint32_t get_imported_function_count() {
		if (!get_mod()) return 0;
		return get_mod()->GetImportedFunctionCount();
	}
	uint32_t set_access_mask(uint32_t mask) {
		if (!get_mod()) return 0;
		script_permissions_enforce_mask(get_mod());
		return get_mod()->SetAccessMask(mask & ~UNCLASSIFIED_PLUGIN_MASK) & ~UNCLASSIFIED_PLUGIN_MASK;
	}
	void set_permissions(CScriptArray* rules) {
		if (!get_mod()) return;
		if (script_module_is_running(get_mod())) throw Poco::IllegalStateException("can't change the permissions of a module that is running");
		if (!rules) return script_permissions_clear(get_mod());
		std::vector<std::string> list;
		for (uint32_t i = 0; i < rules->GetSize(); i++) list.push_back(*(std::string*)rules->At(i));
		script_permissions_set(get_mod(), list);
	}
	CScriptArray* get_permissions() {
		if (!get_mod() || !script_permissions_limited(get_mod())) return nullptr;
		CScriptArray* result = CScriptArray::Create(g_script_engine->GetTypeInfoByDecl("string[]"));
		for (std::string& rule : script_permissions_get(get_mod())) result->InsertLast(&rule);
		return result;
	}
	asIScriptFunction* get_function_by_index(int index) {
		if (!get_mod()) return NULL;
		return check_index(index, get_mod()->GetFunctionCount(), "function") ? get_mod()->GetFunctionByIndex(index) : NULL;
	}
	asIScriptFunction* get_function_by_name(const std::string& name) {
		if (!get_mod()) return NULL;
		return found(get_mod()->GetFunctionByName(name.c_str()), "single function named", name);
	}
	asIScriptFunction* get_function_by_decl(const std::string& name) {
		if (!get_mod()) return NULL;
		return found(get_mod()->GetFunctionByDecl(name.c_str()), "function", name);
	}
	const std::string get_imported_function_decl(uint32_t index) {
		if (!get_mod() || !check_index(index, get_mod()->GetImportedFunctionCount(), "imported function"))
			return "";
		const char* result = get_mod()->GetImportedFunctionDeclaration(index);
		if (!result) return "";
		return std::string(result);
	}
	int get_imported_function_index(const std::string& decl) {
		if (!get_mod())
			return asNO_MODULE;
		return found_index(get_mod()->GetImportedFunctionIndexByDecl(decl.c_str()), "imported function", decl);
	}
	const std::string get_imported_function_module(uint32_t index) {
		if (!get_mod() || !check_index(index, get_mod()->GetImportedFunctionCount(), "imported function"))
			return "";
		const char* result = get_mod()->GetImportedFunctionSourceModule(index);
		if (!result) return "";
		return std::string(result);
	}
	CScriptAny* get_global(uint32_t index) {
		if (!get_mod())
			return NULL;
		if (!check_index(index, get_mod()->GetGlobalVarCount(), "global variable")) return NULL;
		const char* name;
		int type_id;
		if (get_mod()->GetGlobalVar(index, &name, NULL, &type_id) < 0)
			return NULL;
		void* ref = get_mod()->GetAddressOfGlobalVar(index);
		if (!ref) return NULL;
		// An any can only hold the bool, int64 and double primitives, so other numbers are widened to those or they couldn't be retrieved.
		asINT64 int_value;
		double float_value;
		switch (type_id) {
			case asTYPEID_INT8: int_value = *(int8_t*)ref; break;
			case asTYPEID_INT16: int_value = *(int16_t*)ref; break;
			case asTYPEID_INT32: int_value = *(int32_t*)ref; break;
			case asTYPEID_UINT8: int_value = *(uint8_t*)ref; break;
			case asTYPEID_UINT16: int_value = *(uint16_t*)ref; break;
			case asTYPEID_UINT32: int_value = *(uint32_t*)ref; break;
			case asTYPEID_UINT64: int_value = asINT64(*(asQWORD*)ref); break;
			case asTYPEID_FLOAT: float_value = *(float*)ref; return new CScriptAny(&float_value, asTYPEID_DOUBLE, g_script_engine);
			default: return new CScriptAny(ref, type_id, g_script_engine);
		}
		return new CScriptAny(&int_value, asTYPEID_INT64, g_script_engine);
	}
	const std::string get_global_decl(uint32_t index) {
		if (!get_mod())
			return "";
		if (!check_index(index, get_mod()->GetGlobalVarCount(), "global variable")) return "";
		const char* result = get_mod()->GetGlobalVarDeclaration(index);
		if (!result) return "";
		return std::string(result);
	}
	int get_global_index_by_decl(const std::string& decl) {
		if (!get_mod())
			return asNO_MODULE;
		return found_index(get_mod()->GetGlobalVarIndexByDecl(decl.c_str()), "global variable", decl);
	}
	int get_global_index_by_name(const std::string& decl) {
		if (!get_mod())
			return asNO_MODULE;
		return found_index(get_mod()->GetGlobalVarIndexByName(decl.c_str()), "global variable", decl);
	}
	const std::string get_global_name(uint32_t index) {
		if (!get_mod())
			return "";
		if (!check_index(index, get_mod()->GetGlobalVarCount(), "global variable")) return "";
		const char* result;
		if (get_mod()->GetGlobalVar(index, &result) < 0) return "";
		if (!result) return "";
		return std::string(result);
	}
	uint32_t get_type_count() {
		if (!get_mod()) return 0;
		return get_mod()->GetObjectTypeCount();
	}
	asITypeInfo* get_type_by_index(uint32_t index) {
		if (!get_mod()) return NULL;
		return check_index(index, get_mod()->GetObjectTypeCount(), "type") ? get_mod()->GetObjectTypeByIndex(index) : NULL;
	}
	asITypeInfo* get_type_by_name(const std::string& name) {
		if (!get_mod()) return NULL;
		return found(get_mod()->GetTypeInfoByName(name.c_str()), "type", name);
	}
	const std::string get_name() {
		if (!get_mod())
			return "";
		const char* result = get_mod()->GetName();
		if (!result) return "";
		return std::string(result);
	}
	void set_name(const std::string& name) {
		if (!get_mod()) return;
		get_mod()->SetName(name.c_str());
		mod_name = name;
	}
};
script_module* script_get_module(const std::string& name, int mode) {
	asIScriptModule* existing = g_script_engine->GetModule(name.c_str(), asGM_ONLY_IF_EXISTS);
	if (mode == asGM_ALWAYS_CREATE && existing && script_module_is_running(existing)) throw Poco::IllegalStateException("can't replace a module that is running");
	bool exists = mode != asGM_ALWAYS_CREATE && existing;
	asIScriptModule* mod = g_script_engine->GetModule(name.c_str(), (asEGMFlags)mode);
	if (!mod) {
		set_last_error(LAST_ERROR_NOT_FOUND, "there is no module " + name);
		return NULL;
	}
	if (!exists) mod->SetAccessMask(NVGT_SUBSYSTEM_GENERAL | UNCLASSIFIED_PLUGIN_MASK);
	return new script_module(mod, exists);
}
void RegisterScripting(asIScriptEngine* engine) {
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_SCRIPTING);
	engine->RegisterObjectType(_O("script_function"), 0, asOBJ_REF);
	engine->RegisterObjectBehaviour(_O("script_function"), asBEHAVE_ADDREF, _O("void f()"), asMETHOD(asIScriptFunction, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(_O("script_function"), asBEHAVE_RELEASE, _O("void f()"), asMETHOD(asIScriptFunction, Release), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_function"), _O("dictionary@ call(dictionary@ args, string[]@ errors = null, int max_statement_count = 0)"), asFUNCTION(script_function_call), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("dictionary@ opCall(dictionary@ args, string[]@ errors = null, int max_statement_count = 0)"), asFUNCTION(script_function_call), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("bool retrieve(?&out)"), asFUNCTION(script_function_retrieve), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("string get_declared_at(int& row, int& column)"), asFUNCTION(script_function_get_declared_at), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("string get_decl(bool include_object_name, bool include_namespace = true, bool include_param_names = true)"), asFUNCTION(script_function_get_decl), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("string get_decl() property"), asFUNCTION(script_function_get_decl_property), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("string get_name() property"), asFUNCTION(script_function_get_name), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("string get_namespace() property"), asFUNCTION(script_function_get_namespace), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("string get_namespace_name() property"), asFUNCTION(script_function_get_namespace), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("string get_script() property"), asFUNCTION(script_function_get_script_property), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("int get_line() property"), asFUNCTION(script_function_get_line), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("script_function"), _O("bool get_is_explicit() property"), asMETHOD(asIScriptFunction, IsExplicit), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_function"), _O("bool get_is_final() property"), asMETHOD(asIScriptFunction, IsFinal), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_function"), _O("bool get_is_override() property"), asMETHOD(asIScriptFunction, IsOverride), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_function"), _O("bool get_is_private() property"), asMETHOD(asIScriptFunction, IsPrivate), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_function"), _O("bool get_is_property() property"), asMETHOD(asIScriptFunction, IsProperty), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_function"), _O("bool get_is_protected() property"), asMETHOD(asIScriptFunction, IsProtected), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_function"), _O("bool get_is_read_only() property"), asMETHOD(asIScriptFunction, IsReadOnly), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_function"), _O("bool get_is_shared() property"), asMETHOD(asIScriptFunction, IsShared), asCALL_THISCALL);
	RegisterScriptReflection(engine);
	RegisterScriptPermissions(engine);
	engine->SetModuleUserDataCleanupCallback(script_module_sections_cleanup, SCRIPT_MODULE_SECTIONS_USERDATA);
	engine->SetModuleUserDataCleanupCallback(script_module_imports_cleanup, SCRIPT_MODULE_IMPORTS_USERDATA);
	engine->RegisterObjectType(_O("script_module"), 0, asOBJ_REF);
	engine->RegisterObjectBehaviour(_O("script_module"), asBEHAVE_ADDREF, _O("void f()"), asMETHOD(script_module, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(_O("script_module"), asBEHAVE_RELEASE, _O("void f()"), asMETHOD(script_module, Release), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("uint get_max_statement_count() const property"), asMETHOD(script_module, get_max_statement_count), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("void set_max_statement_count(uint count) property"), asMETHOD(script_module, set_max_statement_count), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int add_section(const string&in name, const string&in code, uint line_offset=0)"), asMETHOD(script_module, add_section), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int build(string[]@ errors=null)"), asMETHOD(script_module, build), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int reload(string[]@ errors=null)"), asMETHOD(script_module, reload), asCALL_THISCALL);
	engine->RegisterGlobalFunction(_O("int script_reload(string[]@ errors=null)"), asFUNCTION(script_reload), asCALL_CDECL);
	engine->RegisterObjectMethod(_O("script_module"), _O("string get_bytecode(bool strip_debug_info)"), asMETHOD(script_module, get_bytecode), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int set_bytecode(const string&in code, bool&out debug_info_was_stripped, string[]@ errors=null)"), asMETHOD(script_module, set_bytecode), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int reset_globals(string[]@ errors=null)"), asMETHOD(script_module, reset_globals), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int bind_all_imported_functions()"), asMETHOD(script_module, bind_all_imported_functions), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int bind_imported_function(uint index, script_function@+ func)"), asMETHOD(script_module, bind_imported_function), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int compile_global(const string&in section_name, const string&in code, string[]@ errors=null, uint line_offset=0)"), asMETHOD(script_module, compile_global), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("script_function@ compile_function(const string&in section_name, const string&in code, string[]@ errors=null, bool add_to_module=false, uint line_offset=0)"), asMETHOD(script_module, compile_function), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("void discard()"), asMETHOD(script_module, discard), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("script_function@+ get_function_by_decl(const string&in decl)"), asMETHOD(script_module, get_function_by_decl), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("script_function@+ get_function_by_index(uint index)"), asMETHOD(script_module, get_function_by_index), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("script_function@+ get_function_by_name(const string&in name)"), asMETHOD(script_module, get_function_by_name), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("any@ get_global(uint index)"), asMETHOD(script_module, get_global), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("const string get_global_decl(uint index)"), asMETHOD(script_module, get_global_decl), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int get_global_index_by_decl(const string&in decl)"), asMETHOD(script_module, get_global_index_by_decl), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int get_global_index_by_name(const string&in name)"), asMETHOD(script_module, get_global_index_by_name), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("const string get_global_name(uint index)"), asMETHOD(script_module, get_global_name), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("uint get_function_count()"), asMETHOD(script_module, get_function_count), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("uint get_global_count()"), asMETHOD(script_module, get_global_count), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("uint get_imported_function_count()"), asMETHOD(script_module, get_imported_function_count), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("uint set_access_mask(uint mask)"), asMETHOD(script_module, set_access_mask), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("void set_permissions(const string[]@+ permissions)"), asMETHOD(script_module, set_permissions), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("string[]@ get_permissions()"), asMETHOD(script_module, get_permissions), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("const string get_imported_function_decl(uint index)"), asMETHOD(script_module, get_imported_function_decl), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("int get_imported_function_index(const string&in decl)"), asMETHOD(script_module, get_imported_function_index), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("const string get_imported_function_module(uint index)"), asMETHOD(script_module, get_imported_function_module), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("uint get_type_count()"), asMETHOD(script_module, get_type_count), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("script_type@+ get_type_by_index(uint index)"), asMETHOD(script_module, get_type_by_index), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("script_type@+ get_type_by_name(const string&in name)"), asMETHOD(script_module, get_type_by_name), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("string get_name() property"), asMETHOD(script_module, get_name), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("script_module"), _O("void set_name(const string&in name) property"), asMETHOD(script_module, set_name), asCALL_THISCALL);
	engine->RegisterGlobalFunction(_O("script_module@ script_get_module(const string&in name, int mode=1)"), asFUNCTION(script_get_module), asCALL_CDECL);
}
void RegisterScriptstuff(asIScriptEngine* engine) {
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_UNCLASSIFIED);
	engine->RegisterGlobalProperty("const bool profiler_is_running", &g_is_profiling);
	engine->RegisterGlobalFunction("int get_garbage_collect_mode() property", asFUNCTION(get_garbage_collect_mode), asCALL_CDECL);
	engine->RegisterGlobalFunction("void set_garbage_collect_mode(int mode) property", asFUNCTION(set_garbage_collect_mode), asCALL_CDECL);
	engine->RegisterGlobalFunction("int get_garbage_collect_auto_frequency() property", asFUNCTION(get_garbage_collect_auto_frequency), asCALL_CDECL);
	engine->RegisterGlobalFunction("void set_garbage_collect_auto_frequency(int frequency) property", asFUNCTION(set_garbage_collect_auto_frequency), asCALL_CDECL);
	engine->RegisterGlobalFunction("void garbage_collect(bool full = true)", asFUNCTION(garbage_collect), asCALL_CDECL);
	engine->RegisterGlobalFunction("void start_profiling()", asFUNCTION(start_profiling), asCALL_CDECL);
	engine->RegisterGlobalFunction("void stop_profiling()", asFUNCTION(stop_profiling), asCALL_CDECL);
	engine->RegisterGlobalFunction("void reset_profiler()", asFUNCTION(reset_profiler), asCALL_CDECL);
	engine->RegisterGlobalFunction("string generate_profile(bool reset = true)", asFUNCTION(generate_profile), asCALL_CDECL);
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->RegisterGlobalFunction("string get_call_stack() property", asFUNCTION(get_call_stack), asCALL_CDECL);
	engine->RegisterGlobalFunction("int get_call_stack_size() property", asFUNCTION(get_call_stack_size), asCALL_CDECL);
	engine->RegisterGlobalFunction("string get_SCRIPT_CURRENT_FUNCTION() property", asFUNCTION(get_script_current_function), asCALL_CDECL);
	engine->RegisterGlobalFunction("string get_SCRIPT_CURRENT_FILE() property", asFUNCTION(get_script_current_file), asCALL_CDECL);
	engine->RegisterGlobalFunction("int get_SCRIPT_CURRENT_LINE() property", asFUNCTION(get_script_current_line), asCALL_CDECL);
	engine->RegisterGlobalFunction("string get_SCRIPT_MAIN_PATH() property", asFUNCTION(get_script_path), asCALL_CDECL);
	engine->RegisterGlobalFunction("void assert(bool expression, const string&in fail_text = \"\")", asFUNCTION(script_assert), asCALL_CDECL);
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_UNCLASSIFIED);
	engine->RegisterGlobalFunction("string get_SCRIPT_EXECUTABLE() property", asFUNCTION(get_script_executable), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool get_SCRIPT_COMPILED() property", asFUNCTION(script_compiled), asCALL_CDECL);
	engine->RegisterGlobalFunction("string get_function_signature(?&in)", asFUNCTION(get_function_signature), asCALL_CDECL);
	engine->RegisterGlobalFunction("void acquire_exclusive_lock()", asFUNCTION(asAcquireExclusiveLock), asCALL_CDECL);
	engine->RegisterGlobalFunction("void release_exclusive_lock()", asFUNCTION(asReleaseExclusiveLock), asCALL_CDECL);
	engine->RegisterGlobalFunction("void acquire_shared_lock()", asFUNCTION(asAcquireSharedLock), asCALL_CDECL);
	engine->RegisterGlobalFunction("void release_shared_lock()", asFUNCTION(asReleaseSharedLock), asCALL_CDECL);
	engine->RegisterGlobalFunction("void script_dump_engine_configuration(datastream@+ output)", asFUNCTION(dump_angelscript_engine_configuration), asCALL_CDECL);
	RegisterScripting(engine);
}
