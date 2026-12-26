/* nvgt_library.cpp - NVGT as a library for programs in other languages, see nvgt_library.h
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

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#ifdef _WIN32
	#define NOMINMAX
	#include <windows.h>
	#include <mmsystem.h>
#else
	#include <csignal>
	#include <dlfcn.h>
#endif
#include <Poco/AutoPtr.h>
#include <Poco/File.h>
#include <Poco/Path.h>
#include <Poco/StreamCopier.h>
#include <Poco/UnicodeConverter.h>
#include <Poco/Util/Application.h>
#include <Poco/Util/MapConfiguration.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <angelscript.h>
#include <scriptdictionary.h>
#include <scripthelper.h>
#include "datastreams.h"
#include "embedding.h"
#include "events.h"
#include "input.h"
#include "last_error.h"
#include "nvgt.h"
#include "nvgt_angelscript.h"
#include "pack.h"
#include "random_interface.h"
#include "script_permissions.h"
#include "scriptstuff.h"
#include "serialize.h" // g_string_typeid
#include "sound.h"
#include "sound_nodes.h"
#include "sound_service.h"
#include "threading.h"
#include "tts.h"
#include "UI.h"
#include "version.h"
#include "nvgt_library.h"

extern std::string g_script_messages_err, g_script_messages_line0, g_script_messages_warn, g_script_messages_info; // nvgt_angelscript.cpp
extern int g_script_messages_err_num;

static_assert(sizeof(nvgt_value) == 24 && offsetof(nvgt_value, as) == 16);
static_assert(int(NVGT_ERROR_AUDIO_DEVICE) == int(LAST_ERROR_AUDIO_DEVICE) && int(NVGT_ERROR_CANCELED) == int(LAST_ERROR_CANCELED) && int(NVGT_ERROR_TIMEOUT) == int(LAST_ERROR_TIMEOUT));
static_assert(int(NVGT_AUDIO_PERCENTAGE_ATTRIBUTES) == int(audio_engine::PERCENTAGE_ATTRIBUTES) && int(NVGT_AUDIO_NO_DEVICE) == int(audio_engine::NO_DEVICE));
static_assert(int(NVGT_PCM_UINT8) == int(ma_format_u8) && int(NVGT_PCM_INT16) == int(ma_format_s16) && int(NVGT_PCM_INT32) == int(ma_format_s32) && int(NVGT_PCM_FLOAT32) == int(ma_format_f32));

// Errors. No exception may leave the library, so every function runs its code through guard().
struct library_last_error {
	last_error error;
	std::string callback_text; // Set by nvgt_set_error.
	int exit_code = 0;
};
static thread_local library_last_error g_library_error;
[[noreturn]] static void fail(int code, const std::string& text) { throw error_code_exception(code, text); }
template <class F> static nvgt_result guard(F&& func) noexcept {
	try {
		func();
		return NVGT_OK;
	} catch (const std::exception& e) {
		try {
			g_library_error.error = describe_exception(e);
			if (g_library_error.error.code == NVGT_OK) g_library_error.error.code = NVGT_ERROR_UNKNOWN;
		} catch (...) { g_library_error.error.code = NVGT_ERROR_OUT_OF_MEMORY; }
	} catch (...) {
		g_library_error.error.code = NVGT_ERROR_UNKNOWN;
		g_library_error.error.text.clear();
	}
	return g_library_error.error.code;
}
// For a function of the engine that returns false after calling set_last_error.
class engine_error_watch {
	unsigned int count = last_error_count();
public:
	void check(bool success, const std::string& fallback, int fallback_code = NVGT_ERROR_INVALID_STATE) const {
		if (success) return;
		if (last_error_count() != count) {
			const last_error e = peek_last_error();
			if (e.code != LAST_ERROR_NONE) fail(e.code, e.text);
		}
		fail(fallback_code, fallback);
	}
};
static const char* required(const char* text, const char* name) {
	if (!text) fail(NVGT_ERROR_INVALID_ARGUMENT, std::string(name) + " must not be NULL");
	return text;
}

struct host_function {
	nvgt_function_callback callback;
	void* user_data;
	std::string group, name;
};
struct engine_state {
	uint64_t id = 0;
	nvgt_log_callback log_callback = nullptr;
	void* log_user_data = nullptr;
	Poco::AutoPtr<Poco::Util::MapConfiguration> config;
	std::deque<host_function> functions; // Their addresses must not change.
	std::map<asIScriptFunction*, std::vector<asIScriptFunction*>> default_arguments; // Of functions that are built into NVGT, which exist forever.
	uint64_t next_module = 1;
	std::optional<std::vector<std::string>> permissions; // Of scripts that are loaded from now on.
};
static std::unique_ptr<engine_state> g_state; // Only changes on the main thread while no other one can be in script_thread_begin().
static std::atomic<uint64_t> g_state_id = 0;
static std::mutex g_create_mutex;
static std::mutex g_log_mutex;
static std::recursive_mutex g_build_mutex; // The compiler can only do one thing at a time, and the default namespace of a module or the engine belongs to all threads.
static std::string g_library_path;
static std::atomic<bool> g_run_active = false; // The first exception while a script runs is returned by nvgt_script_run.
static std::string g_run_exception;
static uint64_t g_app_script = 0; // The handle of the script that nvgt_script_start has started, only used on the main thread.

static void write_log(int level, const std::string& text) {
	std::lock_guard<std::mutex> l(g_log_mutex);
	if (g_state && g_state->log_callback) g_state->log_callback(g_state->log_user_data, level, text.c_str());
}
void library_report_exception(const std::string& text) {
	{
		std::lock_guard<std::mutex> l(g_log_mutex);
		if (g_run_active && g_run_exception.empty()) {
			g_run_exception = text;
			return;
		}
	}
	write_log(NVGT_LOG_ERROR, text);
}
SDL_SharedObject* library_load_plugin(const std::string& file_name) {
	try {
		if (Poco::Path(file_name).isAbsolute()) return nullptr;
		const std::string path = Poco::Path(g_library_path).parent().pushDirectory("lib").setFileName(file_name).toString();
		if (!Poco::File(path).exists()) return nullptr;
		#ifdef _WIN32
		std::wstring path_u;
		Poco::UnicodeConverter::convert(path, path_u);
		return reinterpret_cast<SDL_SharedObject*>(LoadLibraryExW(path_u.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH)); // So that libraries which the plugin needs are found beside it. SDL also uses the handle itself.
		#else
		return SDL_LoadObject(path.c_str());
		#endif
	} catch (std::exception&) { return nullptr; }
}

// Handles are numbers that are never used twice, so one that was released can't be mistaken for another.
struct handle_entry {
	virtual ~handle_entry() = default;
};
struct script_entry : handle_entry {
	asIScriptModule* mod;
	std::string name;
	std::atomic<int> users = 0;
	script_entry(asIScriptModule* mod, const std::string& name) : mod(mod), name(name) {}
};
struct value_entry : handle_entry {}; // What nvgt_object_release and values can release.
struct object_entry : value_entry {
	void* object;
	asITypeInfo* type;
	object_entry(void* object, asITypeInfo* type) : object(object), type(type) { type->AddRef(); } // Takes over a reference to the object.
	~object_entry() {
		g_script_engine->ReleaseScriptObject(object, type);
		type->Release();
	}
};
struct variable_entry : value_entry { // What functions of the program that return a reference refer to.
	int type_id;
	asITypeInfo* type; // Null for numbers.
	uint64_t number = 0;
	std::string text;
	void* object = nullptr; // Null, what a handle refers to, or an object that belongs to the variable.
	variable_entry(int type_id) : type_id(type_id), type(g_script_engine->GetTypeInfoById(type_id)) { if (type) type->AddRef(); }
	~variable_entry() {
		if (object) g_script_engine->ReleaseScriptObject(object, type);
		if (type) type->Release();
	}
	void* address() {
		if (type_id == g_string_typeid) return &text;
		if (type_id & asTYPEID_OBJHANDLE) return &object;
		return type_id & asTYPEID_MASK_OBJECT ? object : &number;
	}
};
static std::unordered_map<uint64_t, std::shared_ptr<handle_entry>> g_handles;
static std::shared_mutex g_handles_mutex;
static std::atomic<uint64_t> g_next_handle = 0x1001; // Odd, so that it is never the address of anything.
static uint64_t new_handle_id() { return g_next_handle.fetch_add(2); }
template <class H> static uint64_t handle_id(H* handle) { return uint64_t(reinterpret_cast<uintptr_t>(handle)); }
template <class H> static H* add_handle(std::shared_ptr<handle_entry> entry) {
	const uint64_t id = new_handle_id();
	std::unique_lock<std::shared_mutex> l(g_handles_mutex);
	g_handles.emplace(id, std::move(entry));
	return reinterpret_cast<H*>(uintptr_t(id));
}
template <class E, class H> static std::shared_ptr<E> find_handle(H* handle, const char* what) {
	std::shared_ptr<E> result;
	{
		std::shared_lock<std::shared_mutex> l(g_handles_mutex);
		auto it = g_handles.find(handle_id(handle));
		if (it != g_handles.end()) result = std::dynamic_pointer_cast<E>(it->second);
	}
	if (!result) fail(NVGT_ERROR_INVALID_HANDLE, std::string("this isn't the handle of ") + what + ", or it was already released");
	return result;
}
static std::shared_ptr<object_entry> find_object(nvgt_object* object) {
	auto result = std::dynamic_pointer_cast<object_entry>(find_handle<value_entry>(object, "an object"));
	if (!result) fail(NVGT_ERROR_INVALID_ARGUMENT, "this is a variable instead of an object, nvgt_variable_get returns its value");
	return result;
}
static std::shared_ptr<variable_entry> find_variable(nvgt_object* variable) {
	auto result = std::dynamic_pointer_cast<variable_entry>(find_handle<value_entry>(variable, "a variable"));
	if (!result) fail(NVGT_ERROR_INVALID_ARGUMENT, "this is an object instead of a variable from nvgt_variable_create");
	return result;
}
static const uintptr_t SCRIPT_HANDLE_USERDATA = 0x4e56535a; // Key of the handle that a module belongs to.
static bool remove_handle(uint64_t id) {
	std::shared_ptr<handle_entry> entry; // Released after the mutex, as this can run the destructor of a script class.
	std::unique_lock<std::shared_mutex> l(g_handles_mutex);
	auto it = g_handles.find(id);
	if (it == g_handles.end()) return false;
	entry = std::move(it->second);
	g_handles.erase(it);
	l.unlock();
	return true;
}

// A script can use a reference for as long as the context that received it is executing something, even if the program releases the variable in the meantime.
using variable_set = std::unordered_set<std::shared_ptr<variable_entry>>;
static std::unordered_map<asIScriptContext*, variable_set> g_referenced_variables;
static std::mutex g_referenced_variables_mutex;
static void keep_variable(asIScriptContext* ctx, const std::shared_ptr<variable_entry>& variable) {
	std::lock_guard<std::mutex> l(g_referenced_variables_mutex);
	g_referenced_variables[ctx].insert(variable);
}
void library_context_returned(asIScriptContext* ctx) {
	variable_set variables; // Released after the mutex, as in remove_handle().
	std::lock_guard<std::mutex> l(g_referenced_variables_mutex);
	auto it = g_referenced_variables.find(ctx);
	if (it == g_referenced_variables.end()) return;
	variables.swap(it->second);
	g_referenced_variables.erase(it);
}

// Each function that uses the engine has one of these, so that the engine isn't destroyed under it.
class engine_scope {
	bool counted = false;
public:
	engine_scope(bool main_only = false) {
		if (thread_is_main()) {
			if (!g_state) fail(NVGT_ERROR_INVALID_HANDLE, "the engine doesn't exist");
			return;
		}
		if (!script_thread_begin(asGetActiveContext() != nullptr)) fail(NVGT_ERROR_INVALID_HANDLE, "the engine doesn't exist or is being destroyed");
		counted = true;
		if (g_state && !main_only) return;
		const bool exists = bool(g_state);
		leave();
		if (exists) fail(NVGT_ERROR_INVALID_STATE, "this function can only be called on the thread that created the engine");
		fail(NVGT_ERROR_INVALID_HANDLE, "the engine doesn't exist");
	}
	engine_scope(nvgt_engine* engine, bool main_only = false) : engine_scope(main_only) {
		if (handle_id(engine) == g_state_id) return;
		leave();
		fail(NVGT_ERROR_INVALID_HANDLE, "this isn't the handle of the engine, or it was already destroyed");
	}
	engine_scope(const engine_scope&) = delete;
	~engine_scope() { leave(); }
	void leave() {
		if (!counted) return;
		counted = false;
		if (!asGetActiveContext()) asThreadCleanup(); // The thread belongs to the program, which can't do this when it ends.
		script_thread_end();
	}
};
class script_use {
	std::shared_ptr<script_entry> entry;
public:
	script_use(nvgt_script* script) : entry(find_handle<script_entry>(script, "a script")) { entry->users++; }
	script_use(const script_use&) = delete;
	~script_use() { entry->users--; }
	asIScriptModule* mod() const { return entry->mod; }
	const std::string& name() const { return entry->name; }
};
class context_holder {
	asIScriptContext* ctx;
public:
	context_holder(asIScriptFunction* func) : ctx(g_script_engine->RequestContext()) {
		if (!ctx) fail(NVGT_ERROR_OUT_OF_MEMORY, "unable to create a script context");
		if (ctx->Prepare(func) >= 0) return;
		g_script_engine->ReturnContext(ctx);
		fail(NVGT_ERROR_UNKNOWN, std::string("unable to prepare a call of ") + func->GetDeclaration());
	}
	context_holder(const context_holder&) = delete;
	~context_holder() { g_script_engine->ReturnContext(ctx); }
	asIScriptContext* operator->() const { return ctx; }
	asIScriptContext* get() const { return ctx; }
};
struct function_release {
	void operator()(asIScriptFunction* f) const {
		std::lock_guard<std::recursive_mutex> l(g_build_mutex); // AngelScript gives the ID of a function that no longer exists to the next one, without any lock of its own.
		f->Release();
	}
};
using function_ptr = std::unique_ptr<asIScriptFunction, function_release>;
static void discard_module(asIScriptModule* mod) { // Releases functions as well.
	std::lock_guard<std::recursive_mutex> l(g_build_mutex);
	mod->Discard();
}

static bool is_object_type(int type_id) { return (type_id & (asTYPEID_MASK_OBJECT | asTYPEID_OBJHANDLE)) != 0; }
static bool is_string_type(int type_id) { return type_id == g_string_typeid; }
static int primitive_type(int type_id) { // Turns an enum into its integer type.
	if (type_id <= asTYPEID_DOUBLE) return type_id;
	asITypeInfo* type = g_script_engine->GetTypeInfoById(type_id);
	const int underlying = type ? type->GetUnderlyingTypeId() : 0;
	return underlying > 0 ? underlying : int(asTYPEID_INT32);
}
static std::string type_name(int type_id) {
	const char* name = g_script_engine->GetTypeDeclaration(type_id, true);
	return name ? name : "unknown";
}

static void clear_value(nvgt_value& value) {
	if (value.flags & NVGT_VALUE_OWNED) {
		if (value.type == NVGT_TYPE_STRING) free(const_cast<char*>(value.as.string));
		else if (value.type == NVGT_TYPE_OBJECT) remove_handle(handle_id(value.as.object));
	}
	value = nvgt_null();
}
static void string_to_value(nvgt_value& value, const char* text, size_t length) {
	char* copy = static_cast<char*>(malloc(length + 1));
	if (!copy) throw std::bad_alloc();
	if (length) memcpy(copy, text, length);
	copy[length] = 0;
	value = nvgt_bytes(copy, length);
	value.flags = NVGT_VALUE_OWNED;
}
static nvgt_object* object_to_handle(void* object, asITypeInfo* type) { // The object stays the property of the caller.
	if (type->GetFlags() & asOBJ_SCRIPT_OBJECT) type = static_cast<asIScriptObject*>(object)->GetObjectType();
	if (type->GetFlags() & (asOBJ_VALUE | asOBJ_SCOPED)) {
		object = g_script_engine->CreateScriptObjectCopy(object, type);
		if (!object) fail(NVGT_ERROR_NOT_SUPPORTED, std::string("an object of type ") + type->GetName() + " can't be copied");
	} else g_script_engine->AddRefScriptObject(object, type);
	return add_handle<nvgt_object>(std::make_shared<object_entry>(object, type));
}
template <class T> static nvgt_object* adopt_object(T* object, const char* type) { // Takes over the reference of an object that was created by the engine.
	if (!object) fail(NVGT_ERROR_UNKNOWN, std::string("unable to create an object of type ") + type);
	return add_handle<nvgt_object>(std::make_shared<object_entry>(object, g_script_engine->GetTypeInfoByName(type)));
}
static void load_value(nvgt_value& value, void* address, int type_id) { // The address is that of a number, of a handle or of an object itself.
	value = nvgt_null();
	if (!address || type_id == asTYPEID_VOID) return;
	if (is_string_type(type_id)) {
		const std::string& text = *static_cast<std::string*>(address);
		return string_to_value(value, text.data(), text.size());
	}
	if (is_object_type(type_id)) {
		void* object = type_id & asTYPEID_OBJHANDLE ? *static_cast<void**>(address) : address;
		if (!object) return;
		value = nvgt_handle(object_to_handle(object, g_script_engine->GetTypeInfoById(type_id)));
		value.flags = NVGT_VALUE_OWNED;
		return;
	}
	switch (primitive_type(type_id)) {
		case asTYPEID_BOOL: value = nvgt_bool(*static_cast<bool*>(address)); break;
		case asTYPEID_INT8: value = nvgt_int(*static_cast<int8_t*>(address)); break;
		case asTYPEID_INT16: value = nvgt_int(*static_cast<int16_t*>(address)); break;
		case asTYPEID_INT32: value = nvgt_int(*static_cast<int32_t*>(address)); break;
		case asTYPEID_INT64: value = nvgt_int(*static_cast<int64_t*>(address)); break;
		case asTYPEID_UINT8: value = nvgt_uint(*static_cast<uint8_t*>(address)); break;
		case asTYPEID_UINT16: value = nvgt_uint(*static_cast<uint16_t*>(address)); break;
		case asTYPEID_UINT32: value = nvgt_uint(*static_cast<uint32_t*>(address)); break;
		case asTYPEID_UINT64: value = nvgt_uint(*static_cast<uint64_t*>(address)); break;
		case asTYPEID_FLOAT: value = nvgt_float(*static_cast<float*>(address)); break;
		case asTYPEID_DOUBLE: value = nvgt_float(*static_cast<double*>(address)); break;
	}
}
template <class T> static bool store_integer(void* address, const nvgt_value& value) {
	const bool fits = value.type == NVGT_TYPE_INT ? std::in_range<T>(value.as.integer) : std::in_range<T>(value.as.uinteger);
	if (fits) *static_cast<T*>(address) = value.type == NVGT_TYPE_INT ? T(value.as.integer) : T(value.as.uinteger);
	return fits;
}
static bool store_number(void* address, int type_id, const nvgt_value& value) { // Returns false if the value isn't of a suitable type or doesn't fit.
	type_id = primitive_type(type_id);
	if (type_id == asTYPEID_BOOL) {
		if (value.type != NVGT_TYPE_BOOL) return false;
		*static_cast<bool*>(address) = value.as.boolean != 0;
		return true;
	}
	if (type_id == asTYPEID_FLOAT || type_id == asTYPEID_DOUBLE) {
		double number;
		if (value.type == NVGT_TYPE_FLOAT) number = value.as.number;
		else if (value.type == NVGT_TYPE_INT) number = double(value.as.integer);
		else if (value.type == NVGT_TYPE_UINT) number = double(value.as.uinteger);
		else return false;
		if (type_id == asTYPEID_DOUBLE) *static_cast<double*>(address) = number;
		else {
			if (std::isfinite(number) && std::abs(number) > std::numeric_limits<float>::max()) return false;
			*static_cast<float*>(address) = float(number);
		}
		return true;
	}
	if (value.type != NVGT_TYPE_INT && value.type != NVGT_TYPE_UINT) return false;
	switch (type_id) {
		case asTYPEID_INT8: return store_integer<int8_t>(address, value);
		case asTYPEID_INT16: return store_integer<int16_t>(address, value);
		case asTYPEID_INT32: return store_integer<int32_t>(address, value);
		case asTYPEID_INT64: return store_integer<int64_t>(address, value);
		case asTYPEID_UINT8: return store_integer<uint8_t>(address, value);
		case asTYPEID_UINT16: return store_integer<uint16_t>(address, value);
		case asTYPEID_UINT32: return store_integer<uint32_t>(address, value);
		case asTYPEID_UINT64: return store_integer<uint64_t>(address, value);
	}
	return false;
}
static std::string describe_value(const nvgt_value& value) {
	switch (value.type) {
		case NVGT_TYPE_NULL: return "null";
		case NVGT_TYPE_BOOL: return value.as.boolean ? "true" : "false";
		case NVGT_TYPE_INT: return "the integer " + std::to_string(value.as.integer);
		case NVGT_TYPE_UINT: return "the integer " + std::to_string(value.as.uinteger);
		case NVGT_TYPE_FLOAT: return "the number " + std::to_string(value.as.number);
		case NVGT_TYPE_STRING: return "a string";
		case NVGT_TYPE_OBJECT: return std::string("an object of type ") + find_object(value.as.object)->type->GetName();
	}
	return "a value of unknown type";
}
static void check_value(const nvgt_value& value) {
	if (value.type > NVGT_TYPE_OBJECT) fail(NVGT_ERROR_INVALID_ARGUMENT, "unknown type of value " + std::to_string(value.type));
	if (value.type == NVGT_TYPE_STRING && !value.as.string && value.length) fail(NVGT_ERROR_INVALID_ARGUMENT, "the string of a value must not be NULL");
	if (value.type == NVGT_TYPE_OBJECT) find_object(value.as.object);
}
// A reference to an object as another type that it converts to.
class cast_object {
	std::shared_ptr<object_entry> entry;
	asITypeInfo* target;
	void* object = nullptr;
	bool referenced = false;
public:
	cast_object(nvgt_object* handle, asITypeInfo* target) : entry(find_object(handle)), target(target) {
		if (entry->type == target) object = entry->object;
		else {
			g_script_engine->RefCastObject(entry->object, entry->type, target, &object);
			referenced = object != nullptr;
		}
	}
	cast_object(const cast_object&) = delete;
	~cast_object() { if (referenced) g_script_engine->ReleaseScriptObject(object, target); }
	void* get() const { return object; }
};
template <class T> class native_object {
	cast_object object;
public:
	native_object(nvgt_object* handle, const char* type) : object(handle, g_script_engine->GetTypeInfoByName(type)) {
		if (!object.get()) fail(NVGT_ERROR_INVALID_ARGUMENT, std::string("this object isn't of type ") + type);
	}
	T* operator->() const { return get(); }
	T* get() const { return static_cast<T*>(object.get()); }
};
static void store_value(void* address, int type_id, const nvgt_value& value) { // Assigns to something that has a value already.
	check_value(value);
	bool success = false;
	if (is_string_type(type_id)) {
		if ((success = value.type == NVGT_TYPE_STRING)) static_cast<std::string*>(address)->assign(value.as.string ? value.as.string : "", size_t(value.length));
	} else if (is_object_type(type_id)) {
		asITypeInfo* type = g_script_engine->GetTypeInfoById(type_id);
		if (value.type == NVGT_TYPE_NULL && (type_id & asTYPEID_OBJHANDLE)) {
			void* old = *static_cast<void**>(address);
			*static_cast<void**>(address) = nullptr;
			if (old) g_script_engine->ReleaseScriptObject(old, type);
			success = true;
		} else if (value.type == NVGT_TYPE_OBJECT) {
			cast_object source(value.as.object, type);
			if (source.get() && (type_id & asTYPEID_OBJHANDLE)) {
				g_script_engine->AddRefScriptObject(source.get(), type);
				void* old = *static_cast<void**>(address);
				*static_cast<void**>(address) = source.get();
				if (old) g_script_engine->ReleaseScriptObject(old, type);
				success = true;
			} else if (source.get()) success = source.get() == address || g_script_engine->AssignScriptObject(address, source.get(), type) >= 0;
		}
	} else success = store_number(address, type_id, value);
	if (!success) fail(NVGT_ERROR_INVALID_ARGUMENT, describe_value(value) + " can't be converted to " + type_name(type_id));
}

// Finding functions
struct qualified_name {
	std::string ns, name;
};
static qualified_name split_name(const std::string& text) {
	const size_t pos = text.rfind("::");
	if (pos == std::string::npos) return {"", text};
	return {text.substr(0, pos), text.substr(pos + 2)};
}
// Separates the namespace in front of the name in a declaration, such as "int a::b(int)".
static std::string split_declaration(std::string& declaration) {
	const size_t bracket = declaration.find('(');
	size_t end = bracket;
	while (end > 0 && (declaration[end - 1] == ' ' || declaration[end - 1] == '\t')) end--;
	size_t begin = end;
	while (begin > 0 && !strchr(" \t@&>", declaration[begin - 1])) begin--;
	const qualified_name name = split_name(declaration.substr(begin, end - begin));
	declaration.replace(begin, end - begin, name.name);
	return name.ns;
}
template <class T> class namespace_scope { // For a module or the engine.
	T* target;
	std::string previous;
public:
	namespace_scope(T* target, const std::string& ns) : target(target), previous(target->GetDefaultNamespace()) { if (target->SetDefaultNamespace(ns.c_str()) < 0) fail(NVGT_ERROR_INVALID_ARGUMENT, "invalid namespace " + ns); }
	~namespace_scope() { target->SetDefaultNamespace(previous.c_str()); }
};
using function_list = std::vector<asIScriptFunction*>;
static function_list find_methods(asITypeInfo* type, const std::string& name) {
	function_list result;
	if (name.find('(') != std::string::npos) {
		std::lock_guard<std::recursive_mutex> l(g_build_mutex);
		if (asIScriptFunction* f = type->GetMethodByDecl(name.c_str())) result.push_back(f);
		return result;
	}
	for (asUINT i = 0; i < type->GetMethodCount(); i++) {
		asIScriptFunction* f = type->GetMethodByIndex(i);
		if (name == f->GetName()) result.push_back(f);
	}
	return result;
}
static function_list find_functions(asIScriptModule* mod, const std::string& name) { // Those of the engine if mod is null.
	function_list result;
	if (name.find('(') != std::string::npos) {
		std::lock_guard<std::recursive_mutex> l(g_build_mutex);
		std::string declaration = name;
		const std::string ns = split_declaration(declaration);
		asIScriptFunction* f;
		if (mod) {
			namespace_scope<asIScriptModule> scope(mod, ns);
			f = mod->GetFunctionByDecl(declaration.c_str());
		} else {
			namespace_scope<asIScriptEngine> scope(g_script_engine, ns);
			f = g_script_engine->GetGlobalFunctionByDecl(declaration.c_str());
		}
		if (f) result.push_back(f);
		return result;
	}
	const qualified_name q = split_name(name);
	const asUINT count = mod ? mod->GetFunctionCount() : g_script_engine->GetGlobalFunctionCount();
	for (asUINT i = 0; i < count; i++) {
		asIScriptFunction* f = mod ? mod->GetFunctionByIndex(i) : g_script_engine->GetGlobalFunctionByIndex(i);
		if (q.name == f->GetName() && q.ns == f->GetNamespace()) result.push_back(f);
	}
	return result;
}

// Calls
struct parameter {
	int type_id = 0;
	asDWORD flags = 0;
	const char* default_value = nullptr;
	parameter(asIScriptFunction* func, asUINT index) { func->GetParam(index, &type_id, &flags, nullptr, &default_value); }
	bool is_reference() const { return flags & asTM_INOUTREF; }
	bool is_any() const { return type_id == asTYPEID_VOID || type_id == -1; } // ?&in or ?&out
	bool only_out() const { return (flags & asTM_INOUTREF) == asTM_OUTREF; }
	bool returns_value() const { return (flags & asTM_OUTREF) && !(flags & asTM_CONST); }
};
// How well a value suits a parameter, 0 is best and a negative number means that it doesn't.
static int match_parameter(const parameter& p, const nvgt_value& value) {
	if (p.is_any()) return p.only_out() && value.type == NVGT_TYPE_NULL ? -1 : 6;
	if (is_string_type(p.type_id)) return value.type == NVGT_TYPE_STRING ? 0 : -1;
	if (is_object_type(p.type_id)) {
		if (value.type == NVGT_TYPE_NULL) return p.type_id & asTYPEID_OBJHANDLE ? 0 : -1;
		if (value.type != NVGT_TYPE_OBJECT) return -1;
		asITypeInfo* type = g_script_engine->GetTypeInfoById(p.type_id);
		if (find_object(value.as.object)->type == type) return 0;
		return cast_object(value.as.object, type).get() ? 1 : -1;
	}
	uint64_t unused;
	if (!store_number(&unused, p.type_id, value)) return -1;
	const int type_id = primitive_type(p.type_id);
	int cost = p.type_id > asTYPEID_DOUBLE ? 3 : 0;
	if (value.type == NVGT_TYPE_FLOAT) return type_id == asTYPEID_DOUBLE ? 0 : 1;
	if (value.type == NVGT_TYPE_BOOL) return 0;
	const bool is_signed = type_id >= asTYPEID_INT8 && type_id <= asTYPEID_INT64;
	if (type_id == asTYPEID_FLOAT || type_id == asTYPEID_DOUBLE) return 5;
	if (type_id == asTYPEID_INT8 || type_id == asTYPEID_INT16 || type_id == asTYPEID_UINT8 || type_id == asTYPEID_UINT16) cost++;
	return cost + (is_signed == (value.type == NVGT_TYPE_INT) ? 0 : 2);
}
static int match_function(asIScriptFunction* func, const nvgt_value* arguments, size_t count, std::string& reason) {
	const asUINT parameters = func->GetParamCount();
	if (count > parameters) {
		reason = std::string(func->GetDeclaration()) + " takes fewer arguments";
		return -1;
	}
	int total = 0, out_total = 0; // An argument for an &out parameter always suits, but its type decides between functions that suit equally well.
	for (asUINT i = 0; i < parameters; i++) {
		const parameter p(func, i);
		if (i >= count) {
			if (p.default_value) continue;
			reason = std::string(func->GetDeclaration()) + " takes more arguments";
			return -1;
		}
		int cost = match_parameter(p, arguments[i]);
		if (p.only_out() && (cost >= 0 || !p.is_any())) {
			out_total += p.is_any() ? 1 : cost < 0 ? 9 : cost;
			continue;
		}
		if (cost < 0) {
			reason = "argument " + std::to_string(i + 1) + " of " + func->GetDeclaration() + " can't be " + describe_value(arguments[i]) + (p.is_any() ? ", because its type tells which one is wanted" : "");
			return -1;
		}
		total += cost;
	}
	return total * 1000 + out_total;
}
static asIScriptFunction* choose_function(const function_list& functions, const std::string& name, const nvgt_value* arguments, size_t count) {
	if (functions.empty()) fail(NVGT_ERROR_NOT_FOUND, "there is no function " + name);
	if (count && !arguments) fail(NVGT_ERROR_INVALID_ARGUMENT, "arguments must not be NULL");
	for (size_t i = 0; i < count; i++) check_value(arguments[i]);
	asIScriptFunction* best = nullptr;
	int best_cost = 0;
	bool ambiguous = false;
	std::string reason;
	for (asIScriptFunction* f : functions) {
		const int cost = match_function(f, arguments, count, reason);
		if (cost < 0) continue;
		const bool same = best && cost == best_cost && f->GetParamCount() == best->GetParamCount();
		if (same && f->IsReadOnly() == best->IsReadOnly()) ambiguous = true;
		if (!best || cost < best_cost || cost == best_cost && f->GetParamCount() < best->GetParamCount() || same && best->IsReadOnly() && !f->IsReadOnly()) { // Many methods such as opIndex have a const version too.
			best = f;
			best_cost = cost;
			ambiguous = false;
		}
	}
	if (!best) fail(NVGT_ERROR_INVALID_ARGUMENT, functions.size() == 1 ? reason : "no version of the function " + name + " accepts these arguments, for example " + reason);
	if (ambiguous) fail(NVGT_ERROR_INVALID_ARGUMENT, "several versions of the function " + name + " accept these arguments, use the declaration of the one you mean such as " + best->GetDeclaration());
	return best;
}

static void clear_messages() {
	g_script_messages_err.clear();
	g_script_messages_line0.clear();
	g_script_messages_warn.clear();
	g_script_messages_info.clear();
	g_script_messages_err_num = 0;
}
static std::string take_messages() {
	std::string text = g_script_messages_err + g_script_messages_line0;
	if (text.empty()) text = "the code can't be compiled";
	while (!text.empty() && isspace((unsigned char)text.back())) text.pop_back();
	clear_messages();
	return text;
}
static asIScriptModule* get_scratch_module() { // For code that belongs to no script.
	asIScriptModule* mod = g_script_engine->GetModule("nvgt_library", asGM_CREATE_IF_NOT_EXISTS);
	mod->SetAccessMask(NVGT_SUBSYSTEM_EVERYTHING);
	return mod;
}
static function_ptr compile_function(asIScriptModule* mod, const std::string& ns, const std::string& code, int line_offset = 0) {
	std::lock_guard<std::recursive_mutex> l(g_build_mutex);
	if (!mod) mod = get_scratch_module();
	namespace_scope<asIScriptModule> scope(mod, ns);
	clear_messages();
	asIScriptFunction* func = nullptr;
	if (mod->CompileFunction("nvgt_execute", code.c_str(), line_offset, 0, &func) < 0) fail(NVGT_ERROR_COMPILATION, take_messages());
	function_ptr result(func);
	if (!script_permissions_check(mod, {func})) fail(NVGT_ERROR_ACCESS_DENIED, take_messages());
	func->SetUserData(mod->GetUserData(SCRIPT_HANDLE_USERDATA), SCRIPT_HANDLE_USERDATA); // Such a function has no module.
	clear_messages();
	return result;
}

// Executes a context and turns anything but a normal end into an error.
static void execute(const context_holder& ctx) {
	const int r = library_execute(ctx.get());
	if (library_exit_pending()) {
		if (library_call_depth() < 1) g_library_error.exit_code = library_take_exit();
		fail(NVGT_ERROR_EXITED, "the script called exit()");
	}
	if (r == asEXECUTION_FINISHED) return;
	if (r == asEXECUTION_EXCEPTION) fail(NVGT_ERROR_EXCEPTION, GetExceptionInfo(ctx.get(), true));
	if (r == asEXECUTION_ABORTED) fail(NVGT_ERROR_CANCELED, "the call was aborted because the engine is being destroyed");
	fail(NVGT_ERROR_UNKNOWN, "the function couldn't be executed");
}
static void load_result(const context_holder& ctx, asIScriptFunction* func, nvgt_value* result) {
	if (!result) return;
	asDWORD flags = 0;
	const int type_id = func->GetReturnTypeId(&flags);
	if (type_id == asTYPEID_VOID) return;
	if (flags & asTM_INOUTREF) return load_value(*result, ctx->GetReturnAddress(), type_id);
	if (!is_object_type(type_id)) return load_value(*result, ctx->GetAddressOfReturnValue(), type_id);
	void* object = ctx->GetReturnObject();
	if (object) load_value(*result, type_id & asTYPEID_OBJHANDLE ? static_cast<void*>(&object) : object, type_id);
}
struct argument_slot {
	uint64_t number = 0;
	std::string text;
	void* handle = nullptr;
	void* created = nullptr; // An object for an &out parameter.
	asITypeInfo* type = nullptr;
	int any_type_id = 0; // What was passed for a parameter of any type.
	std::unique_ptr<cast_object> object;
	~argument_slot() {
		if (handle) g_script_engine->ReleaseScriptObject(handle, type);
		if (created) g_script_engine->ReleaseScriptObject(created, type);
	}
};
static void set_number(asIScriptContext* ctx, asUINT index, int type_id, const uint64_t& number) {
	switch (g_script_engine->GetSizeOfPrimitiveType(type_id)) {
		case 1: ctx->SetArgByte(index, *reinterpret_cast<const uint8_t*>(&number)); break;
		case 2: ctx->SetArgWord(index, *reinterpret_cast<const uint16_t*>(&number)); break;
		case 4: ctx->SetArgDWord(index, *reinterpret_cast<const uint32_t*>(&number)); break;
		default: ctx->SetArgQWord(index, number);
	}
}
static void set_argument(const context_holder& ctx, asUINT index, const parameter& p, const nvgt_value& value, argument_slot& slot) {
	int r = 0;
	if (p.is_any()) {
		auto set_any_number = [&](int type_id) {
			store_number(&slot.number, type_id, value);
			r = ctx->SetArgVarType(index, &slot.number, slot.any_type_id = type_id);
		};
		switch (value.type) {
			case NVGT_TYPE_NULL: r = ctx->SetArgVarType(index, &slot.handle, 0); break;
			case NVGT_TYPE_BOOL: set_any_number(asTYPEID_BOOL); break;
			case NVGT_TYPE_INT: set_any_number(asTYPEID_INT64); break;
			case NVGT_TYPE_UINT: set_any_number(asTYPEID_UINT64); break;
			case NVGT_TYPE_FLOAT: set_any_number(asTYPEID_DOUBLE); break;
			case NVGT_TYPE_STRING:
				if (!p.only_out()) slot.text.assign(value.as.string ? value.as.string : "", size_t(value.length));
				r = ctx->SetArgVarType(index, &slot.text, slot.any_type_id = g_string_typeid);
				break;
			default: {
				const auto entry = find_object(value.as.object);
				slot.type = entry->type;
				const bool by_handle = !(slot.type->GetFlags() & (asOBJ_VALUE | asOBJ_SCOPED));
				slot.any_type_id = slot.type->GetTypeId() | (by_handle ? asTYPEID_OBJHANDLE : 0);
				void* address = entry->object;
				if (by_handle) {
					address = &slot.handle;
					if (!p.only_out()) {
						slot.handle = entry->object;
						g_script_engine->AddRefScriptObject(slot.handle, slot.type);
					}
				} else if (p.only_out()) { // The object of the program must not change.
					address = slot.created = g_script_engine->CreateScriptObjectCopy(entry->object, slot.type);
					if (!address) fail(NVGT_ERROR_NOT_SUPPORTED, std::string("an object of type ") + slot.type->GetName() + " can't be copied");
				} else slot.object = std::make_unique<cast_object>(value.as.object, slot.type);
				r = ctx->SetArgVarType(index, address, slot.any_type_id);
			}
		}
	} else if (is_string_type(p.type_id)) {
		if (!p.only_out()) slot.text.assign(value.as.string ? value.as.string : "", size_t(value.length));
		r = ctx->SetArgObject(index, &slot.text);
	} else if (is_object_type(p.type_id)) {
		slot.type = g_script_engine->GetTypeInfoById(p.type_id);
		const bool is_handle = p.type_id & asTYPEID_OBJHANDLE;
		void* object = nullptr;
		if (!p.only_out() && value.type == NVGT_TYPE_OBJECT) {
			slot.object = std::make_unique<cast_object>(value.as.object, slot.type);
			object = slot.object->get();
		} else if (p.only_out() && !is_handle) {
			object = slot.created = g_script_engine->CreateScriptObject(slot.type);
			if (!object) fail(NVGT_ERROR_NOT_SUPPORTED, "unable to create an object of type " + type_name(p.type_id));
		}
		if (is_handle && p.is_reference()) {
			if (object) g_script_engine->AddRefScriptObject(object, slot.type);
			slot.handle = object;
			r = ctx->SetArgAddress(index, &slot.handle);
		} else r = ctx->SetArgObject(index, object);
	} else {
		if (!p.only_out()) store_number(&slot.number, p.type_id, value);
		if (p.is_reference()) r = ctx->SetArgAddress(index, &slot.number);
		else set_number(ctx.get(), index, p.type_id, slot.number);
	}
	if (r < 0) fail(NVGT_ERROR_INVALID_ARGUMENT, "argument " + std::to_string(index + 1) + " can't be passed to " + ctx->GetFunction(0)->GetDeclaration());
}
static void load_argument(const parameter& p, argument_slot& slot, nvgt_value& value) {
	const int type_id = p.is_any() ? slot.any_type_id : p.type_id;
	if (is_string_type(type_id)) load_value(value, &slot.text, type_id);
	else if (is_object_type(type_id)) load_value(value, type_id & asTYPEID_OBJHANDLE ? static_cast<void*>(&slot.handle) : slot.created ? slot.created : slot.object ? slot.object->get() : nullptr, type_id);
	else load_value(value, &slot.number, type_id);
}
// Default arguments are expressions, so a function that returns the value has to be compiled for each.
static asIScriptFunction* get_default_argument(asIScriptFunction* func, asUINT index, const parameter& p, function_ptr& temporary) {
	const bool cached = !func->GetModule() && func->GetFuncType() == asFUNC_SYSTEM;
	std::lock_guard<std::recursive_mutex> l(g_build_mutex);
	if (cached) {
		auto it = g_state->default_arguments.find(func);
		if (it != g_state->default_arguments.end() && it->second[index]) return it->second[index];
	}
	// Only the compiler knows the type of the value for a parameter of any type, and a dictionary keeps it.
	const std::string code = p.is_any() ? std::string("dictionary@ nvgt_execute() { dictionary d = {{\"\", ") + p.default_value + "}}; return d; }" : type_name(p.type_id) + " nvgt_execute() { return " + p.default_value + "; }";
	temporary = compile_function(func->GetModule(), func->GetNamespace() ? func->GetNamespace() : "", code);
	if (!cached) return temporary.get();
	auto& list = g_state->default_arguments[func];
	list.resize(func->GetParamCount());
	return list[index] = temporary.release();
}
static void call_function(asIScriptFunction* func, void* object, nvgt_value* arguments, size_t count, nvgt_value* result) {
	const asUINT parameters = func->GetParamCount();
	std::deque<argument_slot> slots(parameters);
	std::vector<nvgt_value> defaults(parameters > count ? parameters - count : 0, nvgt_null());
	struct cleanup {
		std::vector<nvgt_value>& values;
		~cleanup() { for (nvgt_value& v : values) clear_value(v); }
	} cleanup_defaults{defaults};
	for (asUINT i = asUINT(count); i < parameters; i++) {
		const parameter p(func, i);
		if (p.only_out() || std::string_view(p.default_value) == "void" || p.is_any() && std::string_view(p.default_value) == "null") continue;
		function_ptr temporary;
		asIScriptFunction* f = get_default_argument(func, i, p, temporary);
		context_holder ctx(f);
		execute(ctx);
		if (p.is_any()) {
			const auto value = static_cast<const CScriptDictionary*>(ctx->GetReturnObject())->find("");
			load_value(defaults[i - count], const_cast<void*>(value.GetAddressOfValue()), value.GetTypeId());
		} else load_result(ctx, f, &defaults[i - count]);
	}
	context_holder ctx(func);
	if (object) ctx->SetObject(object);
	for (asUINT i = 0; i < parameters; i++) set_argument(ctx, i, parameter(func, i), i < count ? arguments[i] : defaults[i - count], slots[i]);
	execute(ctx);
	nvgt_value value = nvgt_null();
	load_result(ctx, func, result ? &value : nullptr);
	try {
		for (asUINT i = 0; i < parameters && i < count; i++) {
			const parameter p(func, i);
			if (!p.returns_value()) continue;
			nvgt_value changed = nvgt_null();
			load_argument(p, slots[i], changed);
			clear_value(arguments[i]);
			arguments[i] = changed;
		}
	} catch (...) {
		clear_value(value);
		throw;
	}
	if (result) *result = value;
}
static void prepare_result(nvgt_value* result) { if (result) *result = nvgt_null(); }

// Properties can also be a pair of functions in scripts.
static bool get_accessor(const function_list& functions, void* object, nvgt_value* value) {
	for (asIScriptFunction* f : functions) {
		if (f->GetParamCount() || !f->IsProperty()) continue;
		call_function(f, object, nullptr, 0, value);
		return true;
	}
	return false;
}
static bool set_accessor(const function_list& functions, void* object, const std::string& name, const nvgt_value* value) {
	function_list setters;
	for (asIScriptFunction* f : functions) if (f->GetParamCount() == 1 && f->IsProperty()) setters.push_back(f);
	if (setters.empty()) return false;
	nvgt_value argument = *value;
	argument.flags = 0;
	call_function(choose_function(setters, name, &argument, 1), object, &argument, 1, nullptr);
	return true;
}
static std::string accessor_name(const char* prefix, const std::string& name) {
	qualified_name q = split_name(name);
	return (q.ns.empty() ? "" : q.ns + "::") + prefix + q.name;
}
struct property_address {
	void* address = nullptr;
	int type_id = 0;
	bool is_const = false;
};
static property_address find_global(asIScriptModule* mod, const std::string& name) {
	const qualified_name q = split_name(name);
	property_address result;
	const asUINT count = mod ? mod->GetGlobalVarCount() : g_script_engine->GetGlobalPropertyCount();
	for (asUINT i = 0; i < count; i++) {
		const char* var_name = nullptr, *ns = nullptr;
		if (mod) mod->GetGlobalVar(i, &var_name, &ns, &result.type_id, &result.is_const);
		else g_script_engine->GetGlobalPropertyByIndex(i, &var_name, &ns, &result.type_id, &result.is_const, nullptr, &result.address);
		if (!var_name || q.name != var_name || q.ns != (ns ? ns : "")) continue;
		if (mod) result.address = mod->GetAddressOfGlobalVar(i);
		return result;
	}
	return {};
}
static property_address find_property(const object_entry& object, const std::string& name) {
	property_address result;
	asITypeInfo* type = object.type;
	for (asUINT i = type->GetPropertyCount(); i > 0; i--) { // The last one is preferred, as a class comes after what it inherits.
		const char* property_name = nullptr;
		bool is_private = false, is_protected = false, is_reference = false, is_indirect = false;
		int offset = 0, composite_offset = 0;
		if (type->GetProperty(i - 1, &property_name, &result.type_id, &is_private, &is_protected, &offset, &is_reference, nullptr, &composite_offset, &is_indirect, &result.is_const) < 0 || name != property_name) continue;
		if (is_private || is_protected) fail(NVGT_ERROR_ACCESS_DENIED, "the property " + name + " is private or protected");
		if (type->GetFlags() & asOBJ_SCRIPT_OBJECT) result.address = static_cast<asIScriptObject*>(object.object)->GetAddressOfProperty(i - 1);
		else {
			char* address = static_cast<char*>(object.object) + composite_offset;
			if (is_indirect) address = *reinterpret_cast<char**>(address);
			address += offset;
			result.address = is_reference ? *reinterpret_cast<void**>(address) : address;
		}
		return result;
	}
	return {};
}
static void get_global(asIScriptModule* mod, const char* name, nvgt_value* value) {
	required(name, "name");
	if (!value) fail(NVGT_ERROR_INVALID_ARGUMENT, "value must not be NULL");
	*value = nvgt_null();
	if (const property_address p = find_global(mod, name); p.address) return load_value(*value, p.address, p.type_id);
	if (!get_accessor(find_functions(mod, accessor_name("get_", name)), nullptr, value)) fail(NVGT_ERROR_NOT_FOUND, std::string("there is no variable ") + name);
}
static void set_global(asIScriptModule* mod, const char* name, const nvgt_value* value) {
	required(name, "name");
	if (!value) fail(NVGT_ERROR_INVALID_ARGUMENT, "value must not be NULL");
	if (const property_address p = find_global(mod, name); p.address) {
		if (p.is_const) fail(NVGT_ERROR_ACCESS_DENIED, std::string("the variable ") + name + " is constant");
		return store_value(p.address, p.type_id, *value);
	}
	if (set_accessor(find_functions(mod, accessor_name("set_", name)), nullptr, name, value)) return;
	if (!find_functions(mod, accessor_name("get_", name)).empty()) fail(NVGT_ERROR_ACCESS_DENIED, std::string("the property ") + name + " can only be read");
	fail(NVGT_ERROR_NOT_FOUND, std::string("there is no variable ") + name);
}

// Functions of the program
// The program owns what a reference that it returns refers to, as nothing tells when the script no longer needs it.
static void check_variable_type(int type_id) {
	asITypeInfo* type = is_object_type(type_id) ? g_script_engine->GetTypeInfoById(type_id) : nullptr;
	if (!type || (type_id & asTYPEID_OBJHANDLE)) return;
	if (type->GetFlags() & asOBJ_ASHANDLE) fail(NVGT_ERROR_NOT_SUPPORTED, "variables and references of type " + type_name(type_id) + " aren't supported");
	if ((type->GetFlags() & asOBJ_REF) && !(type->GetFlags() & asOBJ_SCOPED)) fail(NVGT_ERROR_NOT_SUPPORTED, "variables and references of type " + type_name(type_id) + " aren't supported, use the handle " + type_name(type_id) + "@ instead");
}
static void set_return_reference(asIScriptGeneric* gen, asIScriptContext* ctx, const nvgt_value& result) {
	const int type_id = gen->GetReturnTypeId();
	if (result.type != NVGT_TYPE_OBJECT) fail(NVGT_ERROR_INVALID_ARGUMENT, "it is declared to return a reference, so the result must be a variable from nvgt_variable_create instead of " + describe_value(result));
	const auto variable = find_variable(result.as.object);
	if (type_id != variable->type_id && type_id != (variable->type_id | asTYPEID_HANDLETOCONST)) fail(NVGT_ERROR_INVALID_ARGUMENT, "it is declared to return a reference to " + type_name(type_id) + ", but the variable is of type " + type_name(variable->type_id));
	keep_variable(ctx, variable);
	gen->SetReturnAddress(variable->address());
}
static parameter get_host_parameter(asIScriptGeneric* gen, asUINT index) {
	parameter p(gen->GetFunction(), index);
	if (p.is_any()) p.type_id = gen->GetArgTypeId(index); // That of what the script has passed.
	return p;
}
static thread_local asIScriptGeneric* g_host_call = nullptr; // The innermost one on this thread, for nvgt_get_argument_type.
static void call_host(asIScriptGeneric* gen) {
	struct host_call {
		asIScriptGeneric* outer = g_host_call;
		~host_call() { g_host_call = outer; }
	} call;
	g_host_call = gen;
	const host_function& h = *static_cast<host_function*>(gen->GetAuxiliary());
	std::vector<nvgt_value> arguments(gen->GetArgCount(), nvgt_null());
	nvgt_value result = nvgt_null();
	asIScriptContext* ctx = asGetActiveContext();
	try {
		for (asUINT i = 0; i < arguments.size(); i++) {
			const parameter p = get_host_parameter(gen, i);
			if (p.only_out()) {
				if (!is_object_type(p.type_id) && p.type_id != asTYPEID_VOID) memset(gen->GetArgAddress(i), 0, g_script_engine->GetSizeOfPrimitiveType(p.type_id)); // What the script gets if the callback stores nothing.
				continue;
			}
			void* address = p.is_reference() ? gen->GetArgAddress(i) : is_object_type(p.type_id) && !(p.type_id & asTYPEID_OBJHANDLE) ? gen->GetArgObject(i) : gen->GetAddressOfArg(i);
			load_value(arguments[i], address, p.type_id);
		}
		g_library_error.callback_text.clear();
		const nvgt_result code = h.callback(h.user_data, arguments.data(), arguments.size(), &result);
		if (library_exit_pending()) {
			if (ctx) ctx->Abort(); // The callback called a script that called exit().
		} else if (code != NVGT_OK) {
			const std::string text = g_library_error.callback_text.empty() ? "the function " + h.name + " failed with error " + std::to_string(code) : g_library_error.callback_text;
			set_last_error(code, text);
			ctx->SetException(text.c_str());
		} else {
			for (asUINT i = 0; i < arguments.size(); i++) {
				const parameter p = get_host_parameter(gen, i);
				if (p.type_id == asTYPEID_VOID) continue; // The script doesn't want the value.
				if (p.returns_value() && (!p.only_out() || arguments[i].type != NVGT_TYPE_NULL)) store_value(gen->GetArgAddress(i), p.type_id, arguments[i]);
			}
			asDWORD flags = 0;
			const int type_id = gen->GetFunction()->GetReturnTypeId(&flags);
			if (flags & asTM_INOUTREF) set_return_reference(gen, ctx, result);
			else if (type_id == asTYPEID_VOID) {
				if (result.type != NVGT_TYPE_NULL) fail(NVGT_ERROR_INVALID_ARGUMENT, "it is declared to return nothing");
			} else if (is_string_type(type_id)) {
				std::string text;
				store_value(&text, type_id, result);
				gen->SetReturnObject(&text);
			} else if (is_object_type(type_id)) {
				if (type_id & asTYPEID_OBJHANDLE) {
					void* object = nullptr;
					store_value(&object, type_id, result);
					gen->SetReturnObject(object);
					if (object) g_script_engine->ReleaseScriptObject(object, g_script_engine->GetTypeInfoById(type_id));
				} else {
					check_value(result);
					if (result.type != NVGT_TYPE_OBJECT) fail(NVGT_ERROR_INVALID_ARGUMENT, describe_value(result) + " can't be converted to " + type_name(type_id));
					cast_object object(result.as.object, g_script_engine->GetTypeInfoById(type_id));
					if (!object.get()) fail(NVGT_ERROR_INVALID_ARGUMENT, describe_value(result) + " can't be converted to " + type_name(type_id));
					gen->SetReturnObject(object.get());
				}
			} else store_value(gen->GetAddressOfReturnLocation(), type_id, result);
		}
	} catch (const std::exception& e) {
		if (ctx) ctx->SetException(("invalid value from the function " + h.name + ": " + describe_exception(e).text).c_str());
	}
	for (nvgt_value& v : arguments) clear_value(v);
	clear_value(result);
}
// Only a registered function can have parameters of type ?, so they are replaced with an enumeration to check the declaration.
static std::string replace_any_types(const std::string& declaration, asUINT& count) {
	const size_t open = declaration.find('(');
	std::string result = declaration.substr(0, open + 1);
	bool type_expected = true;
	for (size_t pos = open + 1; pos < declaration.size();) {
		asUINT length = 0;
		const asETokenClass token_class = g_script_engine->ParseToken(&declaration[pos], declaration.size() - pos, &length);
		const std::string token = declaration.substr(pos, std::max<asUINT>(length, 1));
		pos += token.size();
		if (token == "?" && type_expected) {
			result += " nvgt_probe_any ";
			count++;
		} else result += token;
		if (token_class != asTC_WHITESPACE && token_class != asTC_COMMENT) type_expected = token == "(" || token == "," || (token == "const" && type_expected);
	}
	return result;
}
// A registration that fails would make Angelscript refuse to compile anything from then on, so everything that can go wrong is checked before.
static void check_host_function(const std::string& ns, std::string declaration, std::string& name) {
	const size_t open = declaration.find('('), close = declaration.rfind(')');
	if (open == std::string::npos || close == std::string::npos || declaration.find_first_not_of(" \t", close + 1) != std::string::npos) fail(NVGT_ERROR_INVALID_ARGUMENT, "invalid declaration, an example of a valid one is \"int add(int a, int b)\"");
	size_t end = open;
	while (end > 0 && isspace((unsigned char)declaration[end - 1])) end--;
	size_t begin = end;
	while (begin > 0 && !strchr(" \t@&>", declaration[begin - 1])) begin--;
	name = declaration.substr(begin, end - begin);
	declaration.replace(begin, end - begin, "nvgt_probe"); // There can be other functions with the real name, which is only tried as that of a method.
	asUINT any_count = 0;
	const std::string code = "funcdef " + replace_any_types(declaration, any_count) + "; interface nvgt_probe_name { void " + name + "(); } enum nvgt_probe_any { nvgt_probe_value }";
	const char* probe_name = "nvgt_library_probe";
	asIScriptModule* probe = g_script_engine->GetModule(probe_name, asGM_ALWAYS_CREATE);
	struct discard {
		asIScriptModule* mod;
		~discard() { discard_module(mod); }
	} discard_probe{probe};
	probe->SetAccessMask(NVGT_SUBSYSTEM_EVERYTHING);
	probe->SetDefaultNamespace(ns.c_str());
	clear_messages();
	probe->AddScriptSection("declaration", code.c_str(), code.size());
	if (probe->Build() < 0 || probe->GetImportedFunctionCount() || probe->GetFunctionCount()) fail(NVGT_ERROR_INVALID_ARGUMENT, "invalid declaration of a function\n" + take_messages());
	clear_messages();
	asITypeInfo* type = probe->GetTypeInfoByName("nvgt_probe");
	asIScriptFunction* signature = type ? type->GetFuncdefSignature() : nullptr;
	if (!signature) fail(NVGT_ERROR_INVALID_ARGUMENT, "invalid declaration of a function");
	asDWORD flags = 0;
	const int return_type_id = signature->GetReturnTypeId(&flags);
	if (flags & asTM_INOUTREF) check_variable_type(return_type_id);
	asITypeInfo* any = probe->GetTypeInfoByName("nvgt_probe_any");
	const int any_type_id = any ? any->GetTypeId() : -1;
	for (asUINT i = 0; i < signature->GetParamCount(); i++) {
		const parameter p(signature, i);
		if (p.type_id != any_type_id) continue;
		if ((p.flags & asTM_INOUTREF) == asTM_INOUTREF) fail(NVGT_ERROR_NOT_SUPPORTED, "a parameter of any type can be ?&in or ?&out, but not ?&inout");
		if (p.is_reference()) any_count--;
	}
	if (any_count) fail(NVGT_ERROR_INVALID_ARGUMENT, "a parameter of any type must be declared as ?&in or ?&out");
	for (asUINT i = 0; i < g_script_engine->GetGlobalFunctionCount(); i++) {
		asIScriptFunction* f = g_script_engine->GetGlobalFunctionByIndex(i);
		if (name != f->GetName() || ns != f->GetNamespace() || f->GetParamCount() != signature->GetParamCount()) continue;
		bool same = true;
		for (asUINT j = 0; j < f->GetParamCount() && same; j++) {
			const parameter a(f, j), b(signature, j);
			same = (a.is_any() ? any_type_id : a.type_id) == b.type_id && a.flags == b.flags;
		}
		if (same) fail(NVGT_ERROR_ALREADY_EXISTS, std::string("there is already a function ") + f->GetDeclaration());
	}
	if (find_global(nullptr, (ns.empty() ? "" : ns + "::") + name).address) fail(NVGT_ERROR_ALREADY_EXISTS, "there is already a variable " + name);
	{
		namespace_scope<asIScriptEngine> scope(g_script_engine, ns);
		if (g_script_engine->GetTypeInfoByName(name.c_str())) fail(NVGT_ERROR_ALREADY_EXISTS, "there is already a type " + name);
	}
}

// The process
class library_application : public Poco::Util::Application {}; // Only holds the configuration.
static void find_library_path() {
	#ifdef _WIN32
	HMODULE library = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&find_library_path), &library); // Threads and callbacks of the system can still be in our code after everything was destroyed, so the library must never be unloaded.
	std::wstring path(32768, 0);
	path.resize(GetModuleFileNameW(library, path.data(), DWORD(path.size())));
	Poco::UnicodeConverter::convert(path, g_library_path);
	#else
	Dl_info info;
	if (dladdr(reinterpret_cast<void*>(&find_library_path), &info) && info.dli_fname) g_library_path = Poco::Path(info.dli_fname).makeAbsolute().toString();
	dlopen(g_library_path.c_str(), RTLD_NOW | RTLD_NOLOAD | RTLD_GLOBAL); // Plugins take some symbols from the library, which they couldn't find if the program loaded it with RTLD_LOCAL. This also prevents it from being unloaded, for the same reason as above.
	#endif
}
static std::vector<asPWORD> g_engine_properties; // As they were before any script could change them.
struct script_settings { // Settings that belong to all scripts. The constructor reads the current ones.
	bool ssl_verify_certificates = get_ssl_verify_certificates();
	bool speedhack_protection = g_speedhack_protection;
	uint64_t timer_default_accuracy = g_timer_default_accuracy;
	unsigned int garbage_collect_auto_frequency = get_garbage_collect_auto_frequency();
	unsigned int netstream_timeout = get_sound_netstream_timeout();
	size_t netstream_buffer_size = g_netstream_buffer_size;
	int panner = sound_get_default_3d_panner(), attenuator = sound_get_default_3d_attenuator();
	void apply() const {
		set_ssl_verify_certificates(ssl_verify_certificates);
		g_speedhack_protection = speedhack_protection;
		g_timer_default_accuracy = timer_default_accuracy;
		set_garbage_collect_auto_frequency(garbage_collect_auto_frequency);
		set_sound_netstream_timeout(netstream_timeout);
		g_netstream_buffer_size = netstream_buffer_size;
		for (int id : {g_audio_basic_panner, g_audio_hrtf_panner}) set_audio_panner_enabled(id, true);
		for (int id : {g_audio_basic_attenuator, g_audio_hrtf_attenuator}) set_audio_attenuator_enabled(id, true);
		sound_set_default_3d_panner(panner);
		sound_set_default_3d_attenuator(attenuator);
	}
};
static std::optional<script_settings> g_original_settings; // As they were before any script could change them.
static void set_hints() { SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1"); }
static void init_process() { // The script engine is kept until the process ends, as pointers to its types are stored in many places.
	if (g_script_engine) return;
	find_library_path();
	SDL_SetMainReady();
	set_hints();
	static library_application* app = nullptr;
	if (!app) {
		#ifndef _WIN32
		// Poco installs handlers for these, but they belong to the program.
		const int signals[] = {SIGILL, SIGBUS, SIGSEGV, SIGSYS, SIGPIPE};
		struct sigaction previous[std::size(signals)];
		for (size_t i = 0; i < std::size(signals); i++) sigaction(signals[i], nullptr, &previous[i]);
		#endif
		app = new library_application();
		app->init(Poco::Util::Application::ArgVec{g_library_path});
		#ifndef _WIN32
		for (size_t i = 0; i < std::size(signals); i++) sigaction(signals[i], &previous[i], nullptr);
		#endif
		app->config().setString("application.dir", Poco::Path(g_library_path).makeParent().toString());
	}
	asIScriptEngine* engine = asCreateScriptEngine();
	if (!engine) fail(NVGT_ERROR_OUT_OF_MEMORY, "unable to create the script engine");
	g_script_engine = engine;
	PreconfigureEngine(engine);
	ConfigureEngineOptions(engine);
	clear_messages();
	if (ConfigureEngine(engine) < 0 || g_script_messages_err_num) {
		const std::string text = take_messages();
		g_script_engine = nullptr; // Not released, something may have stored it.
		fail(NVGT_ERROR_UNKNOWN, "unable to configure the script engine: " + text);
	}
	if (!g_string_typeid) g_string_typeid = engine->GetStringFactory();
	if (!g_original_settings) g_original_settings.emplace();
	for (int i = 1; i < asEP_LAST_PROPERTY; i++) g_engine_properties.push_back(engine->GetEngineProperty(asEEngineProp(i)));
}
static void set_script_arguments(const std::vector<std::string>& arguments) { // The first one is the name of the script.
	CScriptArray* array = CScriptArray::Create(get_array_type("array<string>"));
	g_command_line.clear();
	for (size_t i = 0; i < arguments.size(); i++) {
		array->InsertLast(const_cast<std::string*>(&arguments[i]));
		if (i > 1) g_command_line += " ";
		if (i > 0) g_command_line += arguments[i];
	}
	CScriptArray* old = g_command_line_args;
	g_command_line_args = array;
	if (old) old->Release();
}
static void clear_events() {
	engine_event* const events[] = {&g_on_key_press, &g_on_key_repeat, &g_on_key_release, &g_on_characters, &g_on_mouse_button_down, &g_on_mouse_button_up, &g_on_mouse_move, &g_on_mouse_wheel, &g_on_touch_finger_down, &g_on_touch_finger_up, &g_on_touch_finger_move, &g_on_touch_finger_cancel};
	for (engine_event* e : events) e->clear();
}
static void collect_all_garbage() {
	asUINT previous = 0, size = 0;
	do {
		previous = size;
		g_script_engine->GarbageCollect(asGC_FULL_CYCLE);
		g_script_engine->GetGCStatistics(&size);
	} while (size && size != previous);
}
static void destroy_engine() {
	if (!library_stop_garbage_collection() || !stop_script_threads()) {
		resume_script_threads();
		fail(NVGT_ERROR_TIMEOUT, "a thread is still using the engine");
	}
	if (g_app_script) {
		library_app_abandon();
		SDL_QuitSubSystem(SDL_INIT_EVENTS);
	}
	g_app_script = 0;
	g_run_active = false;
	g_shutting_down = true; // Nothing that still runs, such as a destructor, may start anything new.
	library_end_coroutines();
	clear_events();
	{
		std::unordered_map<uint64_t, std::shared_ptr<handle_entry>> handles;
		std::unique_lock<std::shared_mutex> l(g_handles_mutex);
		handles.swap(g_handles);
		l.unlock();
	}
	set_script_arguments({});
	for (auto& i : g_state->default_arguments) for (asIScriptFunction* f : i.second) if (f) f->Release();
	g_state->default_arguments.clear();
	library_release_contexts(); // They keep what they have last executed.
	while (g_script_engine->GetModuleCount()) g_script_engine->GetModuleByIndex(0)->Discard();
	random_interface* random = new random_pcg(); // The current one may be an object of a script.
	set_default_random(random);
	random->release();
	collect_all_garbage();
	{
		std::unordered_map<asIScriptContext*, variable_set> variables; // Those of contexts that weren't returned.
		std::lock_guard<std::mutex> l(g_referenced_variables_mutex);
		variables.swap(g_referenced_variables);
	}
	DestroyNVGTWindow();
	InputDestroy();
	screen_reader_unload();
	uninit_sound();
	collect_all_garbage();
	library_release_contexts();
	g_original_settings->apply();
	library_reset_input();
	library_reset_profiler();
	library_reset_physics_materials();
	SDL_ResetHints();
	set_hints();
	for (host_function& f : g_state->functions) g_script_engine->RemoveConfigGroup(f.group.c_str()); // Functions that couldn't be removed would stay callable, but there is no script left that could do so.
	Poco::Util::Application::instance().config().removeConfiguration(g_state->config);
	g_include_dirs.clear();
	clear_messages();
	#ifdef _WIN32
	timeEndPeriod(1);
	#endif
	{
		std::lock_guard<std::mutex> l(g_log_mutex);
		g_state.reset();
	}
	g_state_id = 0;
	g_shutting_down = false;
}
static uint64_t g_group_count = 0;

static void run_code(asIScriptModule* mod, const char* code, const char* return_type, nvgt_value* result) {
	required(code, "code");
	const function_ptr func = compile_function(mod, "", std::string(return_type && *return_type ? return_type : "void") + " nvgt_execute() {\n" + code + "\n;}", -1);
	context_holder ctx(func.get());
	execute(ctx);
	load_result(ctx, func.get(), result);
}
static void load_script(nvgt_engine* engine, const std::string& name, const std::string* code, nvgt_script** script) {
	if (!script) fail(NVGT_ERROR_INVALID_ARGUMENT, "script must not be NULL");
	*script = nullptr;
	engine_scope scope(engine, true);
	if (!code && !Poco::File(name).exists()) fail(NVGT_ERROR_NOT_FOUND, name + ": file not found");
	asIScriptModule* mod;
	{
		std::lock_guard<std::recursive_mutex> l(g_build_mutex);
		clear_messages();
		bool refused;
		mod = library_build("nvgt_game:" + std::to_string(g_state->next_module++), name, code, g_state->permissions ? &*g_state->permissions : nullptr, refused);
		if (!mod) fail(refused ? NVGT_ERROR_ACCESS_DENIED : NVGT_ERROR_COMPILATION, take_messages());
		if (!g_script_messages_warn.empty()) write_log(NVGT_LOG_WARNING, g_script_messages_warn);
		clear_messages();
	}
	std::shared_ptr<script_entry> entry = std::make_shared<script_entry>(mod, name);
	entry->users++; // Functions of the program that are called below can already get the handle, but not release it.
	*script = add_handle<nvgt_script>(entry);
	mod->SetUserData(*script, SCRIPT_HANDLE_USERDATA);
	if (g_scriptpath.empty()) g_scriptpath = Poco::Path(name).makeAbsolute().makeParent().toString();
	struct callback_mode {
		const bool previous = g_app_callback_mode;
		~callback_mode() { if (g_app_script) g_app_callback_mode = previous; }
	} restore_callback_mode;
	g_app_callback_mode = library_uses_callbacks(mod); // The global variables of the script may depend on it.
	const bool was_initialising = g_initialising_globals;
	g_initialising_globals = true;
	try {
		if (asIScriptFunction* f = mod->GetFunctionByDecl("bool preglobals()")) {
			nvgt_value result = nvgt_null();
			call_function(f, nullptr, nullptr, 0, &result);
			if (!result.as.boolean) fail(NVGT_ERROR_CANCELED, "the preglobals function of the script returned false");
		}
		asIScriptContext* ctx = g_script_engine->RequestContext();
		const int r = mod->ResetGlobalVars(ctx);
		g_script_engine->ReturnContext(ctx);
		if (library_exit_pending()) {
			if (library_call_depth() < 1) g_library_error.exit_code = library_take_exit();
			fail(NVGT_ERROR_EXITED, "the script called exit()");
		}
		if (r < 0) {
			g_script_messages_err += g_script_messages_info; // This is where Angelscript describes the exception.
			fail(NVGT_ERROR_EXCEPTION, take_messages());
		}
	} catch (...) {
		g_initialising_globals = was_initialising;
		clear_messages();
		remove_handle(handle_id(*script));
		*script = nullptr;
		discard_module(mod);
		throw;
	}
	g_initialising_globals = was_initialising;
	entry->users--;
}

// Running a complete script
static void begin_run(const script_use& use, const char* const* arguments, size_t argument_count) {
	if (library_call_depth() > 0 || asGetActiveContext() || g_app_script) fail(NVGT_ERROR_INVALID_STATE, "a script is already running");
	if (argument_count && !arguments) fail(NVGT_ERROR_INVALID_ARGUMENT, "arguments must not be NULL");
	std::vector<std::string> args = {use.name()};
	for (size_t i = 0; i < argument_count; i++) args.push_back(required(arguments[i], "an argument"));
	set_script_arguments(args);
	{
		std::lock_guard<std::mutex> l(g_log_mutex);
		g_run_exception.clear();
	}
	g_run_active = true;
}
static bool run_has_failed() {
	std::lock_guard<std::mutex> l(g_log_mutex);
	return !g_run_exception.empty();
}
static void end_run(const script_use& use, int retcode, int32_t* exit_code) {
	g_run_active = false;
	if (asIScriptFunction* f = use.mod()->GetFunctionByDecl("void on_exit()")) {
		if (guard([&] { call_function(f, nullptr, nullptr, 0, nullptr); }) == NVGT_ERROR_EXCEPTION) write_log(NVGT_LOG_ERROR, g_library_error.error.text);
	}
	if (exit_code) *exit_code = retcode;
	std::string exception;
	{
		std::lock_guard<std::mutex> l(g_log_mutex);
		exception.swap(g_run_exception);
	}
	if (!exception.empty()) fail(NVGT_ERROR_EXCEPTION, exception);
}
static void end_app(const script_use& use, int retcode, int32_t* exit_code) {
	g_app_script = 0;
	SDL_QuitSubSystem(SDL_INIT_EVENTS);
	end_run(use, retcode, exit_code);
}
static bool begin_app(nvgt_script* script, const script_use& use, const char* const* arguments, size_t argument_count, int32_t* exit_code) { // Returns whether the script continues, as the next function does.
	begin_run(use, arguments, argument_count);
	if (!SDL_InitSubSystem(SDL_INIT_EVENTS)) {
		g_run_active = false;
		fail(NVGT_ERROR_UNKNOWN, std::string("unable to receive events: ") + SDL_GetError());
	}
	g_app_script = handle_id(script);
	int retcode = 0;
	if (library_app_start(use.mod(), retcode)) return true;
	end_app(use, retcode, exit_code);
	return false;
}
static bool iterate_app(const script_use& use, int32_t* exit_code) {
	int retcode = 0;
	const bool running = library_app_iterate(retcode, run_has_failed()); // A thread or a coroutine can fail while the program calls another function of the script.
	garbage_collect_inline_sounds();
	if (!running) end_app(use, retcode, exit_code);
	return running;
}
static void check_app(nvgt_script* script) {
	if (library_call_depth() > 0 || asGetActiveContext()) fail(NVGT_ERROR_INVALID_STATE, "a function that a script has called can't do this");
	if (!g_app_script || handle_id(script) != g_app_script) fail(NVGT_ERROR_INVALID_STATE, "the script wasn't started with nvgt_script_start, or it has ended");
}

// The interface
uint32_t NVGT_CALL nvgt_get_api_version(void) { return NVGT_LIBRARY_API_VERSION; }
const char* NVGT_CALL nvgt_get_version(void) { return NVGT_VERSION.c_str(); }
nvgt_result NVGT_CALL nvgt_get_last_error(void) { return g_library_error.error.code; }
const char* NVGT_CALL nvgt_get_last_error_text(void) { return g_library_error.error.text.c_str(); }
int32_t NVGT_CALL nvgt_get_exit_code(void) { return g_library_error.exit_code; }
void NVGT_CALL nvgt_set_error(nvgt_result code, const char* text) {
	guard([&] {
		g_library_error.callback_text = text ? text : "";
		g_library_error.error = {code, g_library_error.callback_text};
	});
}

nvgt_result NVGT_CALL nvgt_engine_create(const nvgt_options* options, nvgt_engine** engine) {
	return guard([&] {
		if (!engine) fail(NVGT_ERROR_INVALID_ARGUMENT, "engine must not be NULL");
		*engine = nullptr;
		nvgt_options o{};
		if (options) {
			if (options->struct_size < offsetof(nvgt_options, log_callback)) fail(NVGT_ERROR_INVALID_ARGUMENT, "struct_size of the options isn't set");
			memcpy(&o, options, std::min<size_t>(options->struct_size, sizeof(o)));
			for (size_t i = sizeof(o); i < options->struct_size; i++) if (reinterpret_cast<const char*>(options)[i]) fail(NVGT_ERROR_NOT_SUPPORTED, "this version of the library doesn't know all of the options");
			if (o.flags) fail(NVGT_ERROR_NOT_SUPPORTED, "unknown flags");
		}
		std::lock_guard<std::mutex> l(g_create_mutex);
		if (g_state_id) fail(NVGT_ERROR_ALREADY_EXISTS, "there can only be one engine at a time");
		init_process();
		auto state = std::make_unique<engine_state>();
		state->id = new_handle_id();
		state->log_callback = o.log_callback;
		state->log_user_data = o.log_user_data;
		state->config = new Poco::Util::MapConfiguration;
		Poco::Util::Application::instance().config().addWriteable(state->config, Poco::Util::Application::PRIO_APPLICATION - 100); // Before all others, so that everything set from now on is stored here.
		for (int i = 1; i < asEP_LAST_PROPERTY; i++) g_script_engine->SetEngineProperty(asEEngineProp(i), g_engine_properties[i - 1]);
		g_include_dirs = {Poco::Path(g_library_path).makeParent().pushDirectory("include").toString()};
		g_scriptpath.clear();
		g_shutting_down = false;
		g_run_active = false;
		g_run_exception.clear();
		#ifdef _WIN32
		timeBeginPeriod(1);
		#endif
		const uint64_t id = state->id;
		{
			std::lock_guard<std::mutex> l(g_log_mutex);
			g_state = std::move(state);
		}
		library_begin();
		set_script_arguments({});
		g_state_id = id;
		*engine = reinterpret_cast<nvgt_engine*>(uintptr_t(id));
	});
}
nvgt_result NVGT_CALL nvgt_engine_destroy(nvgt_engine* engine) {
	return guard([&] {
		engine_scope scope(engine, true);
		if (library_call_depth() > 0 || asGetActiveContext()) fail(NVGT_ERROR_INVALID_STATE, "the engine can't be destroyed by a function that a script has called");
		std::lock_guard<std::mutex> l(g_create_mutex);
		destroy_engine();
	});
}
nvgt_result NVGT_CALL nvgt_engine_update(nvgt_engine* engine, int32_t* coroutine_count) {
	return guard([&] {
		if (coroutine_count) *coroutine_count = 0;
		engine_scope scope(engine, true);
		if (library_call_depth() > 0) fail(NVGT_ERROR_INVALID_STATE, "a script is running");
		if (g_app_script) fail(NVGT_ERROR_INVALID_STATE, "a script was started with nvgt_script_start, so nvgt_script_iterate does this");
		const int count = library_run_coroutines();
		if (coroutine_count) *coroutine_count = count;
		if (library_exit_pending()) {
			g_library_error.exit_code = library_take_exit();
			fail(NVGT_ERROR_EXITED, "a coroutine called exit()");
		}
		garbage_collect_action();
		garbage_collect_inline_sounds();
	});
}
nvgt_result NVGT_CALL nvgt_engine_set_option(nvgt_engine* engine, const char* name, const char* value) {
	return guard([&] {
		engine_scope scope(engine, true);
		if (!*required(name, "name")) fail(NVGT_ERROR_INVALID_ARGUMENT, "the name must not be empty");
		g_state->config->setString(name, required(value, "value"));
	});
}
nvgt_result NVGT_CALL nvgt_engine_add_include_directory(nvgt_engine* engine, const char* path) {
	return guard([&] {
		engine_scope scope(engine, true);
		const Poco::Path directory = Poco::Path(required(path, "path")).makeAbsolute().makeDirectory();
		if (!Poco::File(directory).exists() || !Poco::File(directory).isDirectory()) fail(NVGT_ERROR_NOT_FOUND, std::string(path) + ": folder not found");
		g_include_dirs.push_back(directory.toString());
	});
}
nvgt_result NVGT_CALL nvgt_engine_load_plugin(nvgt_engine* engine, const char* name) {
	return guard([&] {
		engine_scope scope(engine, true);
		std::string error = std::string("failed to load plugin ") + required(name, "name");
		if (!load_nvgt_plugin(name, &error)) fail(NVGT_ERROR_NOT_FOUND, error);
	});
}
nvgt_result NVGT_CALL nvgt_engine_set_script_permissions(nvgt_engine* engine, const char* const* rules, size_t count) {
	return guard([&] {
		engine_scope scope(engine, true);
		if (!rules && count) fail(NVGT_ERROR_INVALID_ARGUMENT, "rules must not be NULL");
		if (!rules) {
			g_state->permissions.reset();
			return;
		}
		std::vector<std::string> list;
		for (size_t i = 0; i < count; i++) list.push_back(required(rules[i], "a rule"));
		{
			std::lock_guard<std::recursive_mutex> l(g_build_mutex);
			struct probe_module {
				asIScriptModule* mod = g_script_engine->GetModule("nvgt_library_probe", asGM_ALWAYS_CREATE);
				~probe_module() { discard_module(mod); }
			} probe;
			script_permissions_set(probe.mod, list); // Throws if a rule means nothing.
		}
		g_state->permissions = std::move(list);
	});
}
nvgt_result NVGT_CALL nvgt_engine_register_function(nvgt_engine* engine, const char* declaration, nvgt_function_callback callback, void* user_data) {
	return guard([&] {
		engine_scope scope(engine, true);
		std::string decl = required(declaration, "declaration");
		if (!callback) fail(NVGT_ERROR_INVALID_ARGUMENT, "callback must not be NULL");
		if (decl.find('(') == std::string::npos) fail(NVGT_ERROR_INVALID_ARGUMENT, "invalid declaration, an example of a valid one is \"int add(int a, int b)\"");
		std::lock_guard<std::recursive_mutex> l(g_build_mutex);
		const std::string ns = split_declaration(decl);
		std::string name;
		check_host_function(ns, decl, name);
		host_function& h = g_state->functions.emplace_back(host_function{callback, user_data, "library:" + std::to_string(++g_group_count), name});
		g_script_engine->BeginConfigGroup(h.group.c_str());
		g_script_engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
		int r;
		{
			namespace_scope<asIScriptEngine> ns_scope(g_script_engine, ns);
			r = g_script_engine->RegisterGlobalFunction(decl.c_str(), asFUNCTION(call_host), asCALL_GENERIC, &h);
		}
		g_script_engine->EndConfigGroup();
		const std::string messages = take_messages();
		if (r < 0) fail(NVGT_ERROR_INVALID_ARGUMENT, "the function can't be registered\n" + messages);
	});
}

nvgt_result NVGT_CALL nvgt_value_set_string(nvgt_value* value, const char* string, size_t length) {
	return guard([&] {
		if (!value) fail(NVGT_ERROR_INVALID_ARGUMENT, "value must not be NULL");
		if (!string && length) fail(NVGT_ERROR_INVALID_ARGUMENT, "string must not be NULL");
		string_to_value(*value, string, length == SIZE_MAX ? strlen(string) : length);
	});
}
nvgt_result NVGT_CALL nvgt_value_copy(nvgt_value* destination, const nvgt_value* source) {
	return guard([&] {
		if (!destination || !source) fail(NVGT_ERROR_INVALID_ARGUMENT, "the values must not be NULL");
		const nvgt_value value = *source;
		if (value.type == NVGT_TYPE_OBJECT) {
			engine_scope scope;
			*destination = nvgt_handle(add_handle<nvgt_object>(find_handle<value_entry>(value.as.object, "an object")));
			destination->flags = NVGT_VALUE_OWNED;
		} else if (value.type == NVGT_TYPE_STRING) {
			check_value(value);
			string_to_value(*destination, value.as.string, size_t(value.length));
		} else {
			check_value(value);
			*destination = value;
			destination->flags = 0;
		}
	});
}
void NVGT_CALL nvgt_value_clear(nvgt_value* value) {
	if (!value) return;
	if (value->type == NVGT_TYPE_OBJECT && (value->flags & NVGT_VALUE_OWNED)) guard([&] {
		engine_scope scope; // Otherwise the object was already released with the engine.
		clear_value(*value);
	});
	else clear_value(*value);
	*value = nvgt_null();
}

nvgt_result NVGT_CALL nvgt_script_load_file(nvgt_engine* engine, const char* path, nvgt_script** script) {
	return guard([&] { load_script(engine, required(path, "path"), nullptr, script); });
}
nvgt_result NVGT_CALL nvgt_script_load_string(nvgt_engine* engine, const char* name, const char* code, size_t length, nvgt_script** script) {
	return guard([&] {
		required(code, "code");
		const std::string text(code, length == SIZE_MAX ? strlen(code) : length);
		load_script(engine, name && *name ? name : "script", &text, script);
	});
}
nvgt_result NVGT_CALL nvgt_script_release(nvgt_script* script) {
	return guard([&] {
		engine_scope scope(true);
		{
			const auto entry = find_handle<script_entry>(script, "a script");
			if (entry->users > 0) fail(NVGT_ERROR_IN_USE, "the script is being called");
			if (handle_id(script) == g_app_script) fail(NVGT_ERROR_IN_USE, "the script is running, nvgt_script_stop ends it");
			for (asIScriptContext* ctx = asGetActiveContext(); ctx; ctx = nullptr) {
				for (asUINT i = 0; i < ctx->GetCallstackSize(); i++) {
					asIScriptFunction* f = ctx->GetFunction(i);
					if (f && f->GetModule() == entry->mod) fail(NVGT_ERROR_IN_USE, "the script is running");
				}
			}
			std::unique_lock<std::shared_mutex> l(g_handles_mutex);
			g_handles.erase(handle_id(script));
			l.unlock();
			discard_module(entry->mod);
		}
		g_script_engine->GarbageCollect(asGC_FULL_CYCLE);
	});
}
nvgt_result NVGT_CALL nvgt_script_run(nvgt_script* script, const char* const* arguments, size_t argument_count, int32_t* exit_code) {
	return guard([&] {
		if (exit_code) *exit_code = 0;
		engine_scope scope(true);
		script_use use(script);
		if (library_call_depth() > 0 || g_app_script) fail(NVGT_ERROR_INVALID_STATE, "a script is already running");
		if (library_uses_callbacks(use.mod())) {
			bool running = begin_app(script, use, arguments, argument_count, exit_code);
			while (running) {
				const uint64_t start = SDL_GetTicksNS();
				running = iterate_app(use, exit_code);
				if (running) library_app_pace(start);
			}
			return;
		}
		asIScriptFunction* func = use.mod()->GetFunctionByDecl("int main()");
		if (!func) func = use.mod()->GetFunctionByDecl("void main()");
		if (!func) fail(NVGT_ERROR_NOT_FOUND, "the script has no function int main(), void main(), app_result app_iterate() or bool app_iterate()");
		begin_run(use, arguments, argument_count);
		g_app_callback_mode = false;
		bool exited = false;
		int retcode = 0;
		if (!library_run(func, exited, retcode)) {
			g_run_active = false;
			fail(NVGT_ERROR_UNKNOWN, "the function main couldn't be executed");
		}
		end_run(use, retcode, exit_code);
	});
}
template <class F> static nvgt_result control_script(nvgt_script* script, int32_t* running, int32_t* exit_code, F func) { // The function returns whether the script continues.
	return guard([&] {
		if (running) *running = 0;
		if (exit_code) *exit_code = 0;
		engine_scope scope(true);
		script_use use(script);
		const bool continues = func(use);
		if (running) *running = continues;
	});
}
nvgt_result NVGT_CALL nvgt_script_start(nvgt_script* script, const char* const* arguments, size_t argument_count, int32_t* running, int32_t* exit_code) {
	return control_script(script, running, exit_code, [&](const script_use& use) {
		if (!library_app_has_iterate(use.mod())) fail(NVGT_ERROR_NOT_FOUND, "the script has no function app_result app_iterate() or bool app_iterate()");
		return begin_app(script, use, arguments, argument_count, exit_code);
	});
}
nvgt_result NVGT_CALL nvgt_script_iterate(nvgt_script* script, int32_t* running, int32_t* exit_code) {
	return control_script(script, running, exit_code, [&](const script_use& use) {
		check_app(script);
		return iterate_app(use, exit_code);
	});
}
nvgt_result NVGT_CALL nvgt_script_stop(nvgt_script* script, int32_t* exit_code) {
	return control_script(script, nullptr, exit_code, [&](const script_use& use) {
		check_app(script);
		int retcode = 0;
		library_app_stop(retcode);
		end_app(use, retcode, exit_code);
		return false;
	});
}
nvgt_result NVGT_CALL nvgt_script_execute(nvgt_script* script, const char* code, const char* return_type, nvgt_value* result) {
	prepare_result(result);
	return guard([&] {
		engine_scope scope(true);
		script_use use(script);
		run_code(use.mod(), code, return_type, result);
	});
}

nvgt_result NVGT_CALL nvgt_get_calling_script(nvgt_script** script) {
	return guard([&] {
		if (!script) fail(NVGT_ERROR_INVALID_ARGUMENT, "script must not be NULL");
		*script = nullptr;
		if (!g_host_call) fail(NVGT_ERROR_INVALID_STATE, "only a function that a script has called can do this");
		asIScriptContext* ctx = asGetActiveContext();
		asIScriptFunction* caller = ctx && ctx->GetCallstackSize() ? ctx->GetFunction(0) : nullptr;
		asIScriptModule* mod = caller ? caller->GetModule() : nullptr;
		if (caller) *script = static_cast<nvgt_script*>(mod ? mod->GetUserData(SCRIPT_HANDLE_USERDATA) : caller->GetUserData(SCRIPT_HANDLE_USERDATA));
		if (!*script) fail(NVGT_ERROR_NOT_FOUND, "the function wasn't called by the code of a script");
	});
}
nvgt_result NVGT_CALL nvgt_get_argument_type(size_t index, nvgt_value* type) {
	return guard([&] {
		if (!type) fail(NVGT_ERROR_INVALID_ARGUMENT, "type must not be NULL");
		*type = nvgt_null();
		if (!g_host_call) fail(NVGT_ERROR_INVALID_STATE, "only a function that a script has called can do this");
		if (index >= size_t(g_host_call->GetArgCount())) fail(NVGT_ERROR_INVALID_ARGUMENT, "there is no argument " + std::to_string(index));
		const std::string text = type_name(get_host_parameter(g_host_call, asUINT(index)).type_id);
		string_to_value(*type, text.data(), text.size());
	});
}
nvgt_result NVGT_CALL nvgt_variable_create(nvgt_engine* engine, const char* type, const nvgt_value* value, nvgt_object** variable) {
	return guard([&] {
		if (!variable) fail(NVGT_ERROR_INVALID_ARGUMENT, "variable must not be NULL");
		*variable = nullptr;
		engine_scope scope(engine);
		required(type, "type");
		int type_id;
		{
			std::lock_guard<std::recursive_mutex> l(g_build_mutex);
			clear_messages();
			type_id = g_script_engine->GetTypeIdByDecl(type);
			clear_messages();
		}
		if (type_id <= asTYPEID_VOID) fail(NVGT_ERROR_NOT_FOUND, std::string("there is no type ") + type);
		check_variable_type(type_id);
		auto entry = std::make_shared<variable_entry>(type_id);
		if (is_object_type(type_id) && !is_string_type(type_id) && !(type_id & asTYPEID_OBJHANDLE)) {
			entry->object = g_script_engine->CreateScriptObject(entry->type);
			if (!entry->object) fail(NVGT_ERROR_NOT_SUPPORTED, std::string("an object of type ") + type + " can't be created without arguments");
		}
		if (value && value->type != NVGT_TYPE_NULL) store_value(entry->address(), type_id, *value);
		*variable = add_handle<nvgt_object>(entry);
	});
}
nvgt_result NVGT_CALL nvgt_variable_get(nvgt_object* variable, nvgt_value* value) {
	return guard([&] {
		if (!value) fail(NVGT_ERROR_INVALID_ARGUMENT, "value must not be NULL");
		*value = nvgt_null();
		engine_scope scope;
		const auto entry = find_variable(variable);
		load_value(*value, entry->address(), entry->type_id);
	});
}
nvgt_result NVGT_CALL nvgt_variable_set(nvgt_object* variable, const nvgt_value* value) {
	return guard([&] {
		if (!value) fail(NVGT_ERROR_INVALID_ARGUMENT, "value must not be NULL");
		engine_scope scope;
		const auto entry = find_variable(variable);
		store_value(entry->address(), entry->type_id, *value);
	});
}

nvgt_result NVGT_CALL nvgt_script_call(nvgt_script* script, const char* function, nvgt_value* arguments, size_t argument_count, nvgt_value* result) {
	prepare_result(result);
	return guard([&] {
		engine_scope scope;
		script_use use(script);
		required(function, "function");
		call_function(choose_function(find_functions(use.mod(), function), function, arguments, argument_count), nullptr, arguments, argument_count, result);
	});
}
nvgt_result NVGT_CALL nvgt_engine_call(nvgt_engine* engine, const char* function, nvgt_value* arguments, size_t argument_count, nvgt_value* result) {
	prepare_result(result);
	return guard([&] {
		engine_scope scope(engine);
		required(function, "function");
		call_function(choose_function(find_functions(nullptr, function), function, arguments, argument_count), nullptr, arguments, argument_count, result);
	});
}
nvgt_result NVGT_CALL nvgt_script_get_global(nvgt_script* script, const char* name, nvgt_value* value) {
	return guard([&] {
		engine_scope scope;
		script_use use(script);
		get_global(use.mod(), name, value);
	});
}
nvgt_result NVGT_CALL nvgt_script_set_global(nvgt_script* script, const char* name, const nvgt_value* value) {
	return guard([&] {
		engine_scope scope;
		script_use use(script);
		set_global(use.mod(), name, value);
	});
}
nvgt_result NVGT_CALL nvgt_engine_get_global(nvgt_engine* engine, const char* name, nvgt_value* value) {
	return guard([&] {
		engine_scope scope(engine);
		get_global(nullptr, name, value);
	});
}
nvgt_result NVGT_CALL nvgt_engine_set_global(nvgt_engine* engine, const char* name, const nvgt_value* value) {
	return guard([&] {
		engine_scope scope(engine);
		set_global(nullptr, name, value);
	});
}

nvgt_result NVGT_CALL nvgt_object_create(nvgt_engine* engine, nvgt_script* script, const char* type, nvgt_value* arguments, size_t argument_count, nvgt_object** object) {
	return guard([&] {
		if (!object) fail(NVGT_ERROR_INVALID_ARGUMENT, "object must not be NULL");
		*object = nullptr;
		engine_scope scope(engine);
		required(type, "type");
		std::optional<script_use> use;
		if (script) use.emplace(script);
		asITypeInfo* info;
		{
			std::lock_guard<std::recursive_mutex> l(g_build_mutex);
			clear_messages();
			info = use ? use->mod()->GetTypeInfoByDecl(type) : g_script_engine->GetTypeInfoByDecl(type);
			clear_messages();
			if (!info) fail(NVGT_ERROR_NOT_FOUND, std::string("there is no type ") + type);
		}
		if (info->GetFactoryCount()) {
			function_list factories;
			for (asUINT i = 0; i < info->GetFactoryCount(); i++) factories.push_back(info->GetFactoryByIndex(i));
			nvgt_value result = nvgt_null();
			call_function(choose_function(factories, type, arguments, argument_count), nullptr, arguments, argument_count, &result);
			if (result.type != NVGT_TYPE_OBJECT) fail(NVGT_ERROR_UNKNOWN, std::string("unable to create an object of type ") + type);
			*object = result.as.object;
			return;
		}
		if (argument_count) fail(NVGT_ERROR_NOT_SUPPORTED, std::string("an object of type ") + type + " can only be created without arguments, use nvgt_script_execute instead");
		void* created = info->GetFlags() & asOBJ_VALUE && !is_string_type(info->GetTypeId()) ? g_script_engine->CreateScriptObject(info) : nullptr;
		if (!created) fail(NVGT_ERROR_NOT_SUPPORTED, std::string("an object of type ") + type + " can't be created");
		*object = add_handle<nvgt_object>(std::make_shared<object_entry>(created, info));
	});
}
nvgt_result NVGT_CALL nvgt_object_release(nvgt_object* object) {
	return guard([&] {
		engine_scope scope;
		find_handle<value_entry>(object, "an object");
		remove_handle(handle_id(object));
	});
}
nvgt_result NVGT_CALL nvgt_object_call(nvgt_object* object, const char* method, nvgt_value* arguments, size_t argument_count, nvgt_value* result) {
	prepare_result(result);
	return guard([&] {
		engine_scope scope;
		const auto entry = find_object(object);
		required(method, "method");
		call_function(choose_function(find_methods(entry->type, method), std::string(entry->type->GetName()) + "::" + method, arguments, argument_count), entry->object, arguments, argument_count, result);
	});
}
nvgt_result NVGT_CALL nvgt_object_get(nvgt_object* object, const char* property, nvgt_value* value) {
	return guard([&] {
		if (!value) fail(NVGT_ERROR_INVALID_ARGUMENT, "value must not be NULL");
		*value = nvgt_null();
		engine_scope scope;
		const auto entry = find_object(object);
		const std::string name = required(property, "property");
		if (const property_address p = find_property(*entry, name); p.address) return load_value(*value, p.address, p.type_id);
		if (!get_accessor(find_methods(entry->type, "get_" + name), entry->object, value)) fail(NVGT_ERROR_NOT_FOUND, std::string(entry->type->GetName()) + " has no property " + name);
	});
}
nvgt_result NVGT_CALL nvgt_object_set(nvgt_object* object, const char* property, const nvgt_value* value) {
	return guard([&] {
		if (!value) fail(NVGT_ERROR_INVALID_ARGUMENT, "value must not be NULL");
		engine_scope scope;
		const auto entry = find_object(object);
		const std::string name = required(property, "property");
		if (const property_address p = find_property(*entry, name); p.address) {
			if (p.is_const) fail(NVGT_ERROR_ACCESS_DENIED, "the property " + name + " is constant");
			return store_value(p.address, p.type_id, *value);
		}
		if (set_accessor(find_methods(entry->type, "set_" + name), entry->object, name, value)) return;
		if (!find_methods(entry->type, "get_" + name).empty()) fail(NVGT_ERROR_ACCESS_DENIED, "the property " + name + " can only be read");
		fail(NVGT_ERROR_NOT_FOUND, std::string(entry->type->GetName()) + " has no property " + name);
	});
}
nvgt_result NVGT_CALL nvgt_object_get_type(nvgt_object* object, nvgt_value* name) {
	return guard([&] {
		if (!name) fail(NVGT_ERROR_INVALID_ARGUMENT, "name must not be NULL");
		*name = nvgt_null();
		engine_scope scope;
		const std::string text = type_name(find_object(object)->type->GetTypeId());
		string_to_value(*name, text.data(), text.size());
	});
}

// Audio
static void require_default_audio() {
	if (!init_sound()) fail(NVGT_ERROR_AUDIO_DEVICE, "unable to initialize the sound system");
}
nvgt_result NVGT_CALL nvgt_audio_create(nvgt_engine* engine, uint32_t flags, int32_t sample_rate, int32_t channels, nvgt_object** audio) {
	return guard([&] {
		if (!audio) fail(NVGT_ERROR_INVALID_ARGUMENT, "audio must not be NULL");
		*audio = nullptr;
		engine_scope scope(engine);
		if (flags > 31 || sample_rate < 0 || channels < 0 || channels > MA_MAX_CHANNELS) fail(NVGT_ERROR_INVALID_ARGUMENT, "invalid flags, sample rate or number of channels");
		*audio = adopt_object(new_audio_engine(int(flags), sample_rate, channels), "audio_engine");
	});
}
nvgt_result NVGT_CALL nvgt_audio_set_default(nvgt_object* audio) {
	return guard([&] {
		engine_scope scope;
		native_object<audio_engine> e(audio, "audio_engine");
		e->duplicate();
		set_sound_default_engine(e.get());
	});
}
nvgt_result NVGT_CALL nvgt_audio_read(nvgt_object* audio, float* frames, uint64_t frame_count, uint64_t* frames_read) {
	return guard([&] {
		if (frames_read) *frames_read = 0;
		engine_scope scope;
		native_object<audio_engine> e(audio, "audio_engine");
		if (!frames) fail(NVGT_ERROR_INVALID_ARGUMENT, "frames must not be NULL");
		if (!(e->get_flags() & audio_engine::NO_DEVICE)) fail(NVGT_ERROR_INVALID_STATE, "only the output of an audio engine without a device can be read");
		unsigned long long count = 0;
		if (!e->read(frames, frame_count, &count)) fail(NVGT_ERROR_UNKNOWN, "unable to read from the audio engine");
		if (frames_read) *frames_read = count;
	});
}
nvgt_result NVGT_CALL nvgt_audio_set_listener(nvgt_object* audio, uint32_t index, const float* position, const float* direction, const float* world_up) {
	return guard([&] {
		engine_scope scope;
		native_object<audio_engine> e(audio, "audio_engine");
		if (index >= e->get_listener_count()) fail(NVGT_ERROR_INVALID_ARGUMENT, "there is no listener " + std::to_string(index));
		if (position) e->set_listener_position(index, position[0], position[1], position[2]);
		if (direction) e->set_listener_direction(index, direction[0], direction[1], direction[2]);
		if (world_up) e->set_listener_world_up(index, world_up[0], world_up[1], world_up[2]);
	});
}
template <class F> static nvgt_result create_playable(nvgt_engine* engine, nvgt_object* audio, nvgt_object** object, const char* type, F create) {
	return guard([&] {
		if (!object) fail(NVGT_ERROR_INVALID_ARGUMENT, std::string(type) + " must not be NULL");
		*object = nullptr;
		engine_scope scope(engine);
		if (audio) {
			*object = adopt_object(create(native_object<audio_engine>(audio, "audio_engine").get()), type);
			return;
		}
		require_default_audio();
		*object = adopt_object(create(g_audio_engine), type);
	});
}
nvgt_result NVGT_CALL nvgt_mixer_create(nvgt_engine* engine, nvgt_object* audio, nvgt_object** mixer) { return create_playable(engine, audio, mixer, "mixer", new_mixer); }
nvgt_result NVGT_CALL nvgt_sound_create(nvgt_engine* engine, nvgt_object* audio, nvgt_object** sound) { return create_playable(engine, audio, sound, "sound", new_sound); }
template <class F> static nvgt_result use_sound(nvgt_object* object, F func) {
	return guard([&] {
		engine_scope scope;
		native_object<sound> s(object, "sound");
		func(*s.get());
	});
}
template <class F> static nvgt_result use_mixer(nvgt_object* object, F func) {
	return guard([&] {
		engine_scope scope;
		native_object<mixer> m(object, "mixer");
		if (!m->get_ma_sound()) fail(NVGT_ERROR_INVALID_STATE, "no sound is loaded");
		func(*m.get());
	});
}
template <class F> static nvgt_result use_loaded_sound(nvgt_object* object, F func) {
	return use_sound(object, [&](sound& s) {
		if (!s.get_ma_sound()) fail(NVGT_ERROR_INVALID_STATE, "no sound is loaded");
		func(s);
	});
}
static void finish_loading(const sound& s) { // Samples are decoded on another thread, but a program that reads audio itself would miss the beginning of the sound.
	while (!s.is_load_completed()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
static void open_sound(sound& s, const char* path, nvgt_object* pack_handle, bool stream) {
	required(path, "path");
	std::optional<native_object<pack>> p;
	if (pack_handle) {
		p.emplace(pack_handle, "pack_file");
		if (!(*p)->get_is_active()) fail(NVGT_ERROR_INVALID_STATE, "the pack isn't open");
	}
	const pack_interface* source = p ? p->get() : nullptr;
	const engine_error_watch watch;
	watch.check(stream ? s.stream(path, source) : s.load(path, source), std::string(path) + ": unable to load this sound", NVGT_ERROR_INVALID_DATA);
	if (!stream) finish_loading(s);
}
nvgt_result NVGT_CALL nvgt_sound_load(nvgt_object* object, const char* path, nvgt_object* pack) { return use_sound(object, [&](sound& s) { open_sound(s, path, pack, false); }); }
nvgt_result NVGT_CALL nvgt_sound_stream(nvgt_object* object, const char* path, nvgt_object* pack) { return use_sound(object, [&](sound& s) { open_sound(s, path, pack, true); }); }
nvgt_result NVGT_CALL nvgt_sound_load_memory(nvgt_object* object, const void* data, size_t size) {
	return use_sound(object, [&](sound& s) {
		if (!data || !size || size > UINT32_MAX) fail(NVGT_ERROR_INVALID_ARGUMENT, "there must be between 1 byte and 4 GB of data");
		const engine_error_watch watch;
		watch.check(s.load_memory(data, uint32_t(size)), "unable to load the sound data", NVGT_ERROR_INVALID_DATA);
	});
}
nvgt_result NVGT_CALL nvgt_sound_load_pcm(nvgt_object* object, const void* samples, size_t size, int32_t format, int32_t sample_rate, int32_t channels) {
	return use_sound(object, [&](sound& s) {
		if (format != NVGT_PCM_UINT8 && format != NVGT_PCM_INT16 && format != NVGT_PCM_INT32 && format != NVGT_PCM_FLOAT32) fail(NVGT_ERROR_INVALID_ARGUMENT, "unknown format of samples");
		if (sample_rate < 1 || channels < 1 || channels > MA_MAX_CHANNELS) fail(NVGT_ERROR_INVALID_ARGUMENT, "invalid sample rate or number of channels");
		if (!samples || !size || size > UINT32_MAX - 1024 || size % (ma_get_bytes_per_sample(ma_format(format)) * channels)) fail(NVGT_ERROR_INVALID_ARGUMENT, "the size must be a multiple of that of one frame, and less than 4 GB");
		const engine_error_watch watch;
		watch.check(s.load_pcm(const_cast<void*>(samples), uint32_t(size), ma_format(format), sample_rate, channels), "unable to load the samples", NVGT_ERROR_INVALID_DATA);
		finish_loading(s);
	});
}
nvgt_result NVGT_CALL nvgt_sound_play(nvgt_object* object, int32_t looping) { return use_loaded_sound(object, [&](sound& s) { engine_error_watch().check(looping ? s.play_looped() : s.play(), "unable to play the sound"); }); }
nvgt_result NVGT_CALL nvgt_sound_pause(nvgt_object* object) { return use_loaded_sound(object, [&](sound& s) { if (s.get_playing()) engine_error_watch().check(s.pause(), "unable to pause the sound"); }); }
nvgt_result NVGT_CALL nvgt_sound_stop(nvgt_object* object) { return use_loaded_sound(object, [&](sound& s) { s.stop(); }); }
nvgt_result NVGT_CALL nvgt_sound_seek(nvgt_object* object, uint64_t milliseconds) { return use_loaded_sound(object, [&](sound& s) { engine_error_watch().check(s.seek_in_milliseconds(milliseconds), "unable to seek to this position", NVGT_ERROR_INVALID_ARGUMENT); }); }
nvgt_result NVGT_CALL nvgt_sound_get_time(nvgt_object* object, uint64_t* position, uint64_t* length) {
	return use_loaded_sound(object, [&](sound& s) {
		if (position) *position = s.get_position_in_milliseconds();
		if (length) *length = s.get_length_in_milliseconds();
	});
}
nvgt_result NVGT_CALL nvgt_sound_get_playing(nvgt_object* object, int32_t* playing) {
	return use_sound(object, [&](sound& s) {
		if (!playing) fail(NVGT_ERROR_INVALID_ARGUMENT, "playing must not be NULL");
		*playing = s.get_ma_sound() && s.get_playing();
	});
}
static float finite(float value) {
	if (!std::isfinite(value)) fail(NVGT_ERROR_INVALID_ARGUMENT, "the number must be finite");
	return value;
}
nvgt_result NVGT_CALL nvgt_mixer_set_volume(nvgt_object* object, float volume) { return use_mixer(object, [&](mixer& m) { m.set_volume(finite(volume)); }); }
nvgt_result NVGT_CALL nvgt_mixer_set_pan(nvgt_object* object, float pan) { return use_mixer(object, [&](mixer& m) { m.set_pan(finite(pan)); }); }
nvgt_result NVGT_CALL nvgt_mixer_set_pitch(nvgt_object* object, float pitch) { return use_mixer(object, [&](mixer& m) { m.set_pitch(finite(pitch)); }); }
nvgt_result NVGT_CALL nvgt_mixer_set_position(nvgt_object* object, float x, float y, float z) {
	return use_mixer(object, [&](mixer& m) {
		m.set_spatialization_enabled(true);
		m.set_position_3d(finite(x), finite(y), finite(z));
	});
}
nvgt_result NVGT_CALL nvgt_mixer_set_parent(nvgt_object* object, nvgt_object* parent) {
	return guard([&] {
		engine_scope scope;
		native_object<mixer> m(object, "mixer");
		std::optional<native_object<mixer>> p;
		if (parent) p.emplace(parent, "mixer");
		mixer* target = p ? p->get() : nullptr;
		if (m->get_mixer() == target) return;
		if (target && target->get_engine() != m->get_engine()) fail(NVGT_ERROR_INVALID_ARGUMENT, "the mixers belong to different audio engines");
		if (!m->set_mixer(target)) fail(NVGT_ERROR_INVALID_ARGUMENT, "the parent must be a mixer that isn't inside of this one, and not a sound");
	});
}

// Speech
nvgt_result NVGT_CALL nvgt_speech_speak(nvgt_engine* engine, const char* text, int32_t interrupt) {
	return guard([&] {
		engine_scope scope(engine);
		required(text, "text");
		if (!screen_reader_load() || screen_reader_detect().empty()) fail(NVGT_ERROR_NOT_FOUND, "no screen reader is running");
		if (!screen_reader_output(text, interrupt != 0)) fail(NVGT_ERROR_UNKNOWN, "the screen reader didn't accept the text");
	});
}
nvgt_result NVGT_CALL nvgt_speech_stop(nvgt_engine* engine) {
	return guard([&] {
		engine_scope scope(engine);
		if (!screen_reader_load() || !screen_reader_silence()) fail(NVGT_ERROR_NOT_FOUND, "no screen reader is running, or it can't be interrupted");
	});
}
nvgt_result NVGT_CALL nvgt_speech_get_screen_reader(nvgt_engine* engine, nvgt_value* name) {
	return guard([&] {
		if (!name) fail(NVGT_ERROR_INVALID_ARGUMENT, "name must not be NULL");
		*name = nvgt_null();
		engine_scope scope(engine);
		const std::string text = screen_reader_load() ? screen_reader_detect() : "";
		string_to_value(*name, text.data(), text.size());
	});
}

// Packs
static nvgt_result make_pack(nvgt_engine* engine, const char* path, const char* key, nvgt_object** object, bool create) {
	return guard([&] {
		if (!object) fail(NVGT_ERROR_INVALID_ARGUMENT, "pack must not be NULL");
		*object = nullptr;
		engine_scope scope(engine);
		required(path, "path");
		nvgt_object* handle = adopt_object(pack::make(), "pack_file");
		try {
			native_object<pack> p(handle, "pack_file");
			const engine_error_watch watch;
			watch.check(create ? p->create(path, key ? key : "") : p->open(path, key ? key : ""), std::string(path) + ": unable to " + (create ? "create" : "open") + " this pack", NVGT_ERROR_UNKNOWN);
		} catch (...) {
			remove_handle(handle_id(handle));
			throw;
		}
		*object = handle;
	});
}
template <class F> static nvgt_result use_pack(nvgt_object* object, F func) {
	return guard([&] {
		engine_scope scope;
		native_object<pack> p(object, "pack_file");
		if (!p->get_is_active()) fail(NVGT_ERROR_INVALID_STATE, "the pack isn't open");
		func(*p.get());
	});
}
nvgt_result NVGT_CALL nvgt_pack_open(nvgt_engine* engine, const char* path, const char* key, nvgt_object** pack) { return make_pack(engine, path, key, pack, false); }
nvgt_result NVGT_CALL nvgt_pack_create(nvgt_engine* engine, const char* path, const char* key, nvgt_object** pack) { return make_pack(engine, path, key, pack, true); }
nvgt_result NVGT_CALL nvgt_pack_add_file(nvgt_object* object, const char* path, const char* name) { return use_pack(object, [&](pack& p) { engine_error_watch().check(p.add_file(required(path, "path"), required(name, "name")), "unable to add this file, the pack may only be open for reading"); }); }
nvgt_result NVGT_CALL nvgt_pack_add_memory(nvgt_object* object, const char* name, const void* data, size_t size) {
	return use_pack(object, [&](pack& p) {
		required(name, "name");
		if (!data && size) fail(NVGT_ERROR_INVALID_ARGUMENT, "data must not be NULL");
		engine_error_watch().check(p.add_memory(name, std::string(static_cast<const char*>(data ? data : ""), size)), "unable to add this file, the pack may only be open for reading");
	});
}
nvgt_result NVGT_CALL nvgt_pack_read(nvgt_object* object, const char* name, nvgt_value* data) {
	if (data) *data = nvgt_null();
	return use_pack(object, [&](pack& p) {
		if (!data) fail(NVGT_ERROR_INVALID_ARGUMENT, "data must not be NULL");
		if (!p.file_exists(required(name, "name"))) fail(NVGT_ERROR_NOT_FOUND, std::string(name) + ": the pack doesn't contain this file");
		const engine_error_watch watch;
		std::unique_ptr<std::istream> stream(p.get_file(name));
		watch.check(bool(stream), std::string(name) + ": unable to read this file");
		std::string text;
		Poco::StreamCopier::copyToString(*stream, text);
		if (stream->bad() || int64_t(text.size()) != p.get_file_size(name)) fail(NVGT_ERROR_READ, std::string(name) + ": unable to read this file");
		string_to_value(*data, text.data(), text.size());
	});
}
nvgt_result NVGT_CALL nvgt_pack_close(nvgt_object* object) {
	return use_pack(object, [&](pack& p) {
		const unsigned int count = last_error_count();
		p.close();
		if (last_error_count() != count) fail(peek_last_error().code, peek_last_error().text);
	});
}
