/* threading.cpp - code for wrapping threads and multithreading primatives (usually from Poco)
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

#include <algorithm>
#include <atomic>
#include <string>
#include <thread>
#include <type_traits>
#include <Poco/Event.h>
#include <Poco/Format.h>
#include <Poco/Mutex.h>
#include <Poco/NamedMutex.h>
#include <Poco/RefCountedObject.h>
#include <Poco/Runnable.h>
#include <Poco/RWLock.h>
#include <Poco/ScopedLock.h>
#include <Poco/Thread.h>
#include <Poco/ThreadPool.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <functional>
#include <list>
#include <map>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <angelscript.h>
#include <scriptdictionary.h>
#include <scripthelper.h>
#include <obfuscate.h>
#include "debug_adapter.h"
#include "last_error.h"
#include "nvgt.h"
#include "nvgt_angelscript.h"
#include "pocostuff.h"
#include "script_permissions.h"
#include "threading.h"
using namespace Poco;

// When the program ends, everything that belongs to the script is destroyed on the main thread. Threads that run script code are stopped before that.
static std::mutex g_script_threads_mutex; // Protects everything below.
static std::condition_variable g_script_threads_done;
static int g_script_threads = 0;
static bool g_script_threads_closing = false;
static std::unordered_map<asIScriptContext*, Thread*> g_script_thread_contexts; // What is being executed, and the thread or null if Poco doesn't know it.
static std::unordered_multiset<Event*> g_script_thread_waits; // The events that such threads are waiting for.
static std::atomic<bool> g_script_threads_abort_nested = false;
bool script_thread_begin(bool nested) {
	std::lock_guard<std::mutex> l(g_script_threads_mutex);
	if (g_script_threads_closing && !nested) return false;
	g_script_threads++;
	return true;
}
void script_thread_end() {
	std::lock_guard<std::mutex> l(g_script_threads_mutex);
	if (--g_script_threads < 1) g_script_threads_done.notify_all();
}
int script_thread_execute(asIScriptContext* ctx) {
	{
		std::lock_guard<std::mutex> l(g_script_threads_mutex);
		if (g_script_threads_closing) return asEXECUTION_ABORTED;
		g_script_thread_contexts[ctx] = Thread::current();
	}
	clear_last_error(); // A thread of a pool may have run something else before.
	int result = ctx->Execute();
	debug_adapter_thread_end();
	std::lock_guard<std::mutex> l(g_script_threads_mutex);
	g_script_thread_contexts.erase(ctx);
	return result;
}
bool stop_script_threads() {
	static bool gave_up = false;
	#ifdef NVGT_LIBRARY
	gave_up = false; // The process goes on, so the program can try again.
	#endif
	if (gave_up) return false;
	std::unique_lock<std::mutex> l(g_script_threads_mutex);
	g_script_threads_closing = true;
	const auto start = std::chrono::steady_clock::now();
	while (g_script_threads > 0) {
		const auto elapsed = std::chrono::steady_clock::now() - start;
		if (elapsed > std::chrono::seconds(1)) {
			gave_up = true; // Such as a thread that is waiting for a server, or for a mutex that the main thread never unlocked.
			return false;
		}
		if (elapsed > std::chrono::milliseconds(300)) g_script_threads_abort_nested = true;
		// This is repeated because a context forgets about it when it begins to execute, and when the innermost of several nested calls ends.
		for (const auto& i : g_script_thread_contexts) {
			i.first->Abort();
			if (i.second) i.second->wakeUp();
		}
		for (Event* e : g_script_thread_waits) e->set();
		g_script_threads_done.wait_for(l, std::chrono::milliseconds(50));
	}
	return true;
}
bool pause_script_threads(unsigned int ms) {
	std::unique_lock<std::mutex> l(g_script_threads_mutex);
	if (g_script_threads_closing || !g_script_threads_done.wait_for(l, std::chrono::milliseconds(ms), [] { return g_script_threads < 1; })) return false;
	return g_script_threads_closing = true;
}
void resume_script_threads() {
	std::lock_guard<std::mutex> l(g_script_threads_mutex);
	g_script_threads_closing = g_script_threads_abort_nested = false;
}
void script_thread_line_callback(asIScriptContext* ctx) {
	if (g_script_threads_abort_nested.load(std::memory_order_relaxed) && !thread_is_main()) ctx->Abort(); // A function called by the engine can run in a context that isn't known here.
}
// Calls try_wait with short times until it returns true or ms milliseconds have passed, forever if ms is negative. This lets the main thread end the program when another thread has failed or called exit(), as nothing else may ever end the wait. The calling script is aborted in this case.
static bool g_main_thread_wait_ended = false; // Whether this was the reason why the last such wait ended.
template <class F> static bool main_thread_wait(asINT64 ms, F&& try_wait) {
	const auto start = std::chrono::steady_clock::now();
	g_main_thread_wait_ended = false;
	while (true) {
		const asINT64 remaining = ms < 0 ? -1 : std::max<asINT64>(0, ms - std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
		if (try_wait(long(remaining < 0 || remaining > 50 ? 50 : remaining))) return true;
		g_main_thread_wait_ended = main_thread_must_end();
		if (g_main_thread_wait_ended || (remaining >= 0 && remaining <= 50)) return false;
	}
}
// Waits for an event, or forever if ms is negative, but returns when the program ends. The calling script is aborted in this case, so it doesn't matter whether true or false is returned.
static bool script_event_wait(Event& event, long ms) {
	if (thread_is_main()) return main_thread_wait(ms, [&](long step) { return event.tryWait(step); });
	{
		std::lock_guard<std::mutex> l(g_script_threads_mutex);
		if (g_script_threads_closing) return true;
		g_script_thread_waits.insert(&event);
	}
	bool result = true;
	if (ms >= 0) result = event.tryWait(ms);
	else event.wait();
	std::lock_guard<std::mutex> l(g_script_threads_mutex);
	g_script_thread_waits.erase(g_script_thread_waits.find(&event));
	return result;
}
static bool script_threads_ending() {
	if (thread_is_main()) return g_main_thread_wait_ended;
	std::lock_guard<std::mutex> l(g_script_threads_mutex);
	return g_script_threads_closing;
}
bool script_thread_wait(unsigned int ms) {
	Event event;
	const bool result = script_event_wait(event, ms);
	return thread_is_main() ? !g_main_thread_wait_ended : !result;
}

// Calls func with a null pointer of the c++ type matching a primitive or enum type ID, returning false for any other type.
template<typename F> static bool visit_primitive_type(asIScriptEngine* engine, int type_id, F&& func) {
	if (type_id > asTYPEID_DOUBLE && !(type_id & (asTYPEID_MASK_OBJECT | asTYPEID_OBJHANDLE))) { // enum
		asITypeInfo* type = engine->GetTypeInfoById(type_id);
		type_id = type ? type->GetUnderlyingTypeId() : asTYPEID_VOID;
	}
	switch (type_id) {
		case asTYPEID_BOOL: func((bool*)nullptr); return true;
		case asTYPEID_INT8: func((int8_t*)nullptr); return true;
		case asTYPEID_INT16: func((int16_t*)nullptr); return true;
		case asTYPEID_INT32: func((int32_t*)nullptr); return true;
		case asTYPEID_INT64: func((asINT64*)nullptr); return true;
		case asTYPEID_UINT8: func((uint8_t*)nullptr); return true;
		case asTYPEID_UINT16: func((uint16_t*)nullptr); return true;
		case asTYPEID_UINT32: func((uint32_t*)nullptr); return true;
		case asTYPEID_UINT64: func((asQWORD*)nullptr); return true;
		case asTYPEID_FLOAT: func((float*)nullptr); return true;
		case asTYPEID_DOUBLE: func((double*)nullptr); return true;
		default: return false;
	}
}
// Converts between primitive types as a normal script function call would.
static bool convert_primitive(asIScriptEngine* engine, const void* source, int source_type_id, void* destination, int destination_type_id) {
	bool converted = false;
	visit_primitive_type(engine, source_type_id, [&](auto* s) {
		visit_primitive_type(engine, destination_type_id, [&](auto* d) {
			using S = std::remove_pointer_t<decltype(s)>;
			using D = std::remove_pointer_t<decltype(d)>;
			if constexpr(std::is_same_v<S, bool> != std::is_same_v<D, bool> && sizeof(S) != sizeof(D)) return;
			else {
				if constexpr(std::is_floating_point_v<S> && std::is_unsigned_v<D> && !std::is_same_v<D, bool>) *(D*)destination = (D)(asINT64)*(const S*)source;
				else *(D*)destination = (D)*(const S*)source;
				converted = true;
			}
		});
	});
	return converted;
}

// We'll put the code for the highest level of nvgt's multithreading support on the top this time. This allows an nvgt user to write a line of code such as async<string> result(url_get, "https://nvgt.dev"); and after result.try_wait(ms) returns true, user can fetch result with result.value or opImplCast.
class async_result : public RefCountedObject, public Runnable {
	void* value;
	asITypeInfo* subtype;
	int subtypeid;
	Thread* task; // A pointer instead of a direct object because if an async_result object is created from a thread pool or has not yet been set up, a specific thread will not exist for it.
	asIScriptContext* ctx; // The angelscript context used to call the function asynchronously, stored as a property because we need to pass it between functions in this class without arguments.
	void* delegate_object; // If called with a method delegate, unwrap it and hold a reference to the target object until the call completes so returning value-type objects (like string) works reliably.
	asITypeInfo* delegate_object_type;
	std::vector<std::pair<void*, asITypeInfo*>> value_args; // Value typed arguments must be copied before being passed to the destination function on another thread, this is because such arguments reside on the stack and so they would otherwise get destroyed when the async_result::call method unwinds but well before the destination function returns. Store pointers to such copied arguments here so they can be released later. This also has a reference to each object that was passed through a handle to a parameter that is a reference, which doesn't keep it alive by itself.
	std::vector<asQWORD> primitive_ref_args; // Storage for primitive arguments of parameters that are references, such as const int&in, which must likewise outlive the call to async_result::call.
	std::string exception; // Set to an exception string if an exception is thrown from within the async function call.
public:
	Event progress; // Public so that some functions in this object can be called directly from Angelscript such as wait and tryWait.
	async_result(asITypeInfo* t) : value(nullptr), subtype(t), subtypeid(subtype->GetSubTypeId()), progress(Event::EVENT_MANUALRESET), task(nullptr), ctx(nullptr), delegate_object(nullptr), delegate_object_type(nullptr) {}
	~async_result() {
		if (task) angelscript_refcounted_release<Thread>(task);
		release_delegate();
		release_value_args();
		if (value) {
			if ((subtypeid & asTYPEID_MASK_OBJECT) && *(void**)value) subtype->GetEngine()->ReleaseScriptObject(*(void**)value, subtype->GetSubType());
			free(value);
		}
	}
	void* get_value() {
		if (!ctx) throw NullValueException("Object not initialized");
		wait();
		if (!progress.tryWait(0)) throw Exception("function call aborted");
		if (exception != "") throw Exception(exception);
		if ((subtypeid & asTYPEID_MASK_OBJECT) && !(subtypeid & asTYPEID_OBJHANDLE))
			return *(void**)value;
		else return value;
	}
	std::string get_exception() { return progress.tryWait(0) ? exception : ""; }
	void wait() {
		if (!ctx) throw NullValueException("Object not initialized");
		if (thread_is_main()) script_event_wait(progress, -1);
		else progress.wait(); // This also ends when the program does, as the other thread is aborted.
	}
	// Whether an argument is the object whose method makes the call.
	static bool is_this(asIScriptContext* caller, void* object, asITypeInfo* type) {
		if (!(type->GetFlags() & asOBJ_SCRIPT_OBJECT)) return false;
		asUINT level = 0;
		while (level + 1 < caller->GetCallstackSize() && caller->GetFunction(level) && *caller->GetFunction(level)->GetName() == '$') level++; // The factory of this template is a function of its own.
		return object == caller->GetThisPointer(level);
	}
	// Creating a copy runs the constructors of a script class. If these make another async call that needs a copy as well, this would never end.
	static void* copy_argument(void* object, asITypeInfo* type, std::string& error) {
		static thread_local int depth = 0;
		static thread_local bool too_deep = false;
		const int max_depth = 50;
		void* result = nullptr;
		if (depth >= max_depth) too_deep = true;
		else {
			depth++;
			result = g_script_engine->CreateScriptObjectCopy(object, type);
			depth--;
		}
		if (!result) error = too_deep ? format("Copying an object of type %s for an async call makes another async call that copies one, pass a handle to it instead", std::string(type->GetName())) : "Cannot copy object for argument %u of async function call";
		if (!depth) too_deep = false;
		return result;
	}
	bool call(asIScriptGeneric* gen, ThreadPool* pool = nullptr) {
		asIScriptContext* aCtx = asGetActiveContext();
		asIScriptEngine* engine = aCtx->GetEngine();
		asIScriptFunction* func;
		int func_typeid = gen->GetArgTypeId(1);
		asITypeInfo* func_type = engine->GetTypeInfoById(func_typeid);
		if (!func_type || !(func_type->GetFlags() & asOBJ_FUNCDEF)) {
			aCtx->SetException("First argument to async must be a callable function");
			return false;
		}
		void* func_arg = gen->GetArgAddress(1);
		if (func_typeid & asTYPEID_OBJHANDLE) {
			// When a global function is cast directly to a funcdef in a const ?&in argument, AngelScript passes the asIScriptFunction object itself rather than a pointer to a handle slot. Every asIScriptFunction shares the same vtable pointer.
			asIScriptFunction* known = aCtx->GetFunction();
			if (func_arg && known && *(void**)func_arg == *(void**)known) func = (asIScriptFunction*)func_arg;
			else func = func_arg ? *(asIScriptFunction**)func_arg : nullptr;
		} else func = (asIScriptFunction*)func_arg;
		if (!func) {
			aCtx->SetException("Cannot call a null function asynchronously");
			return false;
		}
		if (func->GetFuncType() == asFUNC_DELEGATE) {
			delegate_object = func->GetDelegateObject();
			delegate_object_type = func->GetDelegateObjectType();
			func = func->GetDelegateFunction();
			if (delegate_object && delegate_object_type)
				engine->AddRefScriptObject(delegate_object, delegate_object_type);
		}
		if (!func) {
			release_delegate();
			aCtx->SetException("Cannot call an invalid delegate asynchronously");
			return false;
		}
		if (func->GetReturnTypeId() != subtypeid) {
			release_delegate();
			aCtx->SetException(format("return type of %s is incompatible with async result type %s", std::string(func->GetDeclaration()), std::string(engine->GetTypeDeclaration(subtypeid))).c_str());
			return false;
		}
		ctx = engine->RequestContext();
		if (!ctx || ctx->Prepare(func) < 0 || (delegate_object && ctx->SetObject(delegate_object) < 0)) {
			aCtx->SetException("Async can't prepare calling context");
			if (ctx) engine->ReturnContext(ctx);
			ctx = nullptr;
			release_delegate();
			return false;
		}
		asIScriptContext* defCtx = nullptr; // We may need an extra context if we are required to evaluate expressions for default arguments.
		auto cleanup_call_error = [&]() {
			if (defCtx) engine->ReturnContext(defCtx);
			if (ctx) {
				engine->ReturnContext(ctx);
				ctx = nullptr;
			}
			release_delegate();
			release_value_args();
		};
		primitive_ref_args.assign(func->GetParamCount(), 0);
		for (unsigned int i = 0; i < func->GetParamCount(); i++) {
			// In this context, param will be the argument as being received by the calling function and arg will be the argument as being passed to this async::call function.
			int param_typeid, arg_typeid;
			asITypeInfo* param_type, * arg_type;
			asDWORD param_flags, arg_flags;
			const char* param_default;
			int success = func->GetParam(i, &param_typeid, &param_flags, nullptr, &param_default);
			if (success < 0) {
				aCtx->SetException(format("Angelscript error %d while setting art %u of async call to %s", success, i, std::string(func->GetDeclaration())).c_str());
				cleanup_call_error();
				return false;
			}
			bool param_is_primitive_ref = (param_flags & asTM_INOUTREF) == asTM_INREF && visit_primitive_type(engine, param_typeid, [](auto*) {});
			if (gen->GetArgCount() - 2 <= i) {
				if (!param_default) {
					aCtx->SetException("Not enough arguments");
					cleanup_call_error();
					return false;
				}
				// We must initialize the default arguments ourselves.
				if (!defCtx) defCtx = engine->RequestContext();
				if (!defCtx) {
					aCtx->SetException("Cannot attain context to evaluate default async call argument expressions");
					cleanup_call_error();
					return false;
				}
				param_type = engine->GetTypeInfoById(param_typeid);
				bool param_is_value_object = param_typeid & asTYPEID_MASK_OBJECT && !(param_typeid & asTYPEID_OBJHANDLE);
				if (param_is_value_object) {
					// Create a copy of the object.
					void* obj = engine->CreateScriptObject(param_type);
					if (!obj) {
						aCtx->SetException(format("Cannot create empty object for default assign of argument %u of async function call", i + 1).c_str());
						cleanup_call_error();
						return false;
					}
					*(void**)ctx->GetAddressOfArg(i) = obj;
				}
				void* default_ref = param_is_primitive_ref ? &primitive_ref_args[i] : param_is_value_object? *(void**)ctx->GetAddressOfArg(i) : ctx->GetAddressOfArg(i);
				if (std::string_view(param_default) == "void") success = ctx->SetArgObject(i, nullptr);
				else if (script_permissions_limited(func->GetModule())) success = asNOT_SUPPORTED; // The expression is only compiled now, so what it uses was never checked.
				else success = ExecuteString(engine, format("return %s;", std::string(param_default)).c_str(), default_ref, param_typeid, func->GetModule(), defCtx);
				if (success >= 0 && param_is_primitive_ref) success = ctx->SetArgAddress(i, default_ref);
				if (success < 0) {
					aCtx->SetException(format("Angelscript error %d while setting default argument %u in async call to %s", success, i + 1, std::string(func->GetDeclaration())).c_str());
					cleanup_call_error();
					return false;
				}
				continue;
			}
			arg_typeid = gen->GetArgTypeId(i + 2);
			arg_type = engine->GetTypeInfoById(arg_typeid);
			param_type = engine->GetTypeInfoById(param_typeid);
			success = asINVALID_ARG;
			if (arg_typeid == asTYPEID_VOID) success = ctx->SetArgAddress(i, nullptr);
			else if (arg_typeid & asTYPEID_MASK_OBJECT && !(arg_type && param_type && (arg_type == param_type || arg_type->DerivesFrom(param_type) || arg_type->Implements(param_type)))) success = asINVALID_TYPE;
			else if (param_is_primitive_ref) success = convert_primitive(engine, gen->GetArgAddress(i + 2), arg_typeid, &primitive_ref_args[i], param_typeid) ? ctx->SetArgAddress(i, &primitive_ref_args[i]) : asINVALID_TYPE;
			else if (!(arg_typeid & (asTYPEID_MASK_OBJECT | asTYPEID_OBJHANDLE))) success = !(param_flags & asTM_INOUTREF) && convert_primitive(engine, gen->GetArgAddress(i + 2), arg_typeid, ctx->GetAddressOfArg(i), param_typeid) ? asSUCCESS : asINVALID_TYPE;
			else if (arg_typeid & asTYPEID_MASK_OBJECT && (arg_typeid & asTYPEID_OBJHANDLE || is_this(aCtx, gen->GetArgAddress(i + 2), arg_type) && (param_typeid & asTYPEID_OBJHANDLE || (param_flags & asTM_INOUTREF) == asTM_INOUTREF && !(param_flags & asTM_CONST)))) {
				void* obj = arg_typeid & asTYPEID_OBJHANDLE ? *(void**)gen->GetArgAddress(i + 2) : gen->GetArgAddress(i + 2);
				success = ctx->SetArgObject(i, obj);
				if (success >= 0 && obj && param_flags & asTM_INOUTREF && !(param_typeid & asTYPEID_OBJHANDLE)) {
					engine->AddRefScriptObject(obj, arg_type);
					value_args.emplace_back(obj, arg_type);
				}
			} else if (arg_typeid & asTYPEID_MASK_OBJECT) {
				std::string error;
				void* obj = copy_argument(gen->GetArgAddress(i + 2), arg_type, error);
				if (!obj) {
					aCtx->SetException(format(error, i + 1).c_str());
					cleanup_call_error();
					return false;
				}
				success = ctx->SetArgObject(i, obj);
				if (success >= 0) value_args.emplace_back(obj, arg_type);
				else engine->ReleaseScriptObject(obj, arg_type);
			}
			if (success < 0) {
				aCtx->SetException(format("Angelscript error %d while setting argument %u in async call to %s", success, i + 1, std::string(func->GetDeclaration())).c_str());
				cleanup_call_error();
				return false;
			}
		}
		if (defCtx) engine->ReturnContext(defCtx);
		defCtx = nullptr;
		if (!script_thread_begin()) {
			aCtx->SetException("Cannot call a function asynchronously while the program is ending");
			cleanup_call_error();
			return false;
		}
		// Finally our context is actually prepared for execution, which will take place in the thread we're about to spin up.
		duplicate(); // Insure that this object won't get destroyed while the function is executing encase the user chose not to keep a handle to the async_result.
		try {
			if (pool) pool->start(*this);
			else {
				task = angelscript_refcounted_factory<Thread>();
				task->start(*this);
			}
		} catch (...) {
			script_thread_end();
			engine->ReturnContext(ctx);
			ctx = nullptr;
			release_delegate();
			release_value_args();
			release();
			throw;
		}
		return true;
	}
	void run() {
		int result = script_thread_execute(ctx);
		if (result == asEXECUTION_ABORTED) exception = "function call aborted";
		else if (result == asEXECUTION_SUSPENDED) exception = "function call suspended";
		else if (result == asEXECUTION_EXCEPTION) exception = ctx->GetExceptionString();
		else if (result == asEXECUTION_FINISHED && subtypeid != asTYPEID_VOID) {
			// Looking at and being heavily enspired from the scriptgrid addon as I write this.
			if (subtypeid & asTYPEID_MASK_OBJECT) value = malloc(sizeof(uintptr_t));
			else value = malloc(ctx->GetEngine()->GetSizeOfPrimitiveType(subtypeid));
			if ((subtypeid & asTYPEID_MASK_OBJECT) && !(subtypeid & asTYPEID_OBJHANDLE)) *(void**)value = ctx->GetEngine()->CreateScriptObjectCopy(ctx->GetReturnObject(), subtype->GetSubType());
			else if (subtypeid & asTYPEID_OBJHANDLE) {
				*(void**)value = ctx->GetReturnObject();
				if (*(void**)value) ctx->GetEngine()->AddRefScriptObject(*(void**)value, subtype->GetSubType());
			} else if (subtypeid == asTYPEID_BOOL || subtypeid == asTYPEID_INT8 || subtypeid == asTYPEID_UINT8) *(char*)value = ctx->GetReturnByte();
			else if (subtypeid == asTYPEID_INT16 || subtypeid == asTYPEID_UINT16) *(int16_t*)value = ctx->GetReturnWord();
			else if (subtypeid == asTYPEID_INT32 || subtypeid == asTYPEID_UINT32 || subtypeid > asTYPEID_DOUBLE) *(int*)value = ctx->GetReturnDWord();
			else if (subtypeid == asTYPEID_FLOAT) *(float*)value = ctx->GetReturnFloat();
			else if (subtypeid == asTYPEID_INT64 || subtypeid == asTYPEID_UINT64) *(asQWORD*)value = ctx->GetReturnQWord();
			else if (subtypeid == asTYPEID_DOUBLE) *(double*)value = ctx->GetReturnDouble();
		}
		ctx->GetEngine()->ReturnContext(ctx);
		release_delegate();
		release_value_args();
		progress.set();
		release();
		script_thread_end();
	}
	void release_delegate() {
		if (delegate_object && delegate_object_type) {
			subtype->GetEngine()->ReleaseScriptObject(delegate_object, delegate_object_type);
			delegate_object = nullptr;
			delegate_object_type = nullptr;
		}
	}
	void release_value_args() {
		for (const auto& obj : value_args) g_script_engine->ReleaseScriptObject(obj.first, obj.second);
		value_args.clear();
	}
	bool complete() { return ctx && progress.tryWait(0); }
	bool failed() { return progress.tryWait(0) && exception != ""; }
};
async_result* async_unprepared_factory(asITypeInfo* type) { return new async_result(type); }
void async_factory(asIScriptGeneric* gen) {
	asITypeInfo* ti = *(asITypeInfo**)gen->GetAddressOfArg(0);
	async_result* r = new async_result(ti);
	if (!r->call(gen)) delete r;
	else *(async_result**)gen->GetAddressOfReturnLocation() = r;
}

// A queue of values of any type that threads can use to send messages to each other. Functions of the engine that might run script code or lock the garbage collector are never called while the queue is locked, because the garbage collector locks the queue to enumerate its references.
class thread_queue {
	struct item {
		asQWORD number; // The bytes of a primitive.
		void* object;
	};
	struct waiter {
		Event event;
		bool woken = false; // By wake_up_all.
	};
	typedef std::map<int, std::deque<item>, std::greater<int>> item_map; // Highest priority first, without empty deques.
	asITypeInfo* type;
	asIScriptEngine* engine;
	int subtype_id;
	asITypeInfo* subtype; // Null for primitives.
	bool is_handle, is_reference;
	std::mutex mutex; // Protects everything below except the reference count.
	item_map items;
	unsigned int count;
	bool closed;
	std::list<waiter*> waiters; // In the order in which they began to wait.
	int ref_count;
	bool gc_flag;
	void release_item(const item& i) {
		if (i.object) engine->ReleaseScriptObject(i.object, subtype);
	}
public:
	thread_queue(asITypeInfo* type) : type(type), engine(type->GetEngine()), subtype_id(type->GetSubTypeId()), subtype(type->GetSubType()), is_handle(subtype_id & asTYPEID_OBJHANDLE), is_reference(false), count(0), closed(false), ref_count(1), gc_flag(false) {
		type->AddRef();
		if (!(subtype_id & (asTYPEID_MASK_OBJECT | asTYPEID_OBJHANDLE))) subtype = nullptr; // Such as an enum.
		else is_reference = is_handle || subtype->GetFlags() & asOBJ_REF;
		if (type->GetFlags() & asOBJ_GC) engine->NotifyGarbageCollectorOfNewObject(this, type);
	}
	~thread_queue() {
		clear();
		type->Release();
	}
	void add_ref() {
		gc_flag = false;
		asAtomicInc(ref_count);
	}
	void release() {
		gc_flag = false;
		if (asAtomicDec(ref_count) < 1) delete this;
	}
	int get_ref_count() { return ref_count; }
	void set_gc_flag() { gc_flag = true; }
	bool get_gc_flag() { return gc_flag; }
	void enum_references(asIScriptEngine*) {
		if (!subtype || (!is_reference && !(subtype->GetFlags() & asOBJ_GC))) return;
		std::lock_guard<std::mutex> l(mutex);
		for (const auto& p : items) {
			for (const item& i : p.second) {
				if (!i.object) continue;
				if (is_reference) engine->GCEnumCallback(i.object);
				else engine->ForwardGCEnumReferences(i.object, subtype);
			}
		}
	}
	void release_references(asIScriptEngine*) { clear(); }
	bool enqueue(const void* value, int priority) {
		if (get_closed()) return false;
		item i = {0, nullptr};
		if (!subtype) memcpy(&i.number, value, engine->GetSizeOfPrimitiveType(subtype_id));
		else if (is_handle) {
			i.object = *(void* const*)value;
			if (i.object) engine->AddRefScriptObject(i.object, subtype);
		} else {
			i.object = engine->CreateScriptObjectCopy(const_cast<void*>(value), subtype);
			if (!i.object) {
				asIScriptContext* ctx = asGetActiveContext();
				if (ctx && ctx->GetState() == asEXECUTION_ACTIVE) ctx->SetException("Cannot copy the value into the queue");
				return false;
			}
		}
		{
			std::lock_guard<std::mutex> l(mutex);
			if (!closed) {
				items[priority].push_back(i);
				count++;
				if (!waiters.empty()) {
					waiters.front()->event.set();
					waiters.pop_front();
				}
				return true;
			}
		}
		release_item(i);
		return false;
	}
	// Waits for up to ms milliseconds, or forever if ms is negative.
	bool take(void* value, asINT64 ms) {
		item i = {0, nullptr};
		bool found = false;
		waiter w;
		const auto start = std::chrono::steady_clock::now();
		{
			std::unique_lock<std::mutex> l(mutex);
			while (true) {
				if (count > 0) {
					auto first = items.begin();
					i = first->second.front();
					if (i.object && is_reference) { // The reference moves out of sight of the garbage collector, tell it that the object is in use before it can miss it.
						engine->AddRefScriptObject(i.object, subtype);
						engine->ReleaseScriptObject(i.object, subtype);
					}
					first->second.pop_front();
					if (first->second.empty()) items.erase(first);
					count--;
					found = true;
					break;
				}
				asINT64 remaining = ms < 0 ? -1 : ms - std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
				if (closed || w.woken || (ms >= 0 && remaining <= 0)) break;
				waiters.push_back(&w);
				l.unlock();
				try {
					script_event_wait(w.event, long(std::min<asINT64>(remaining, 1000000000)));
				} catch (...) {
					l.lock();
					waiters.remove(&w);
					throw;
				}
				const bool ending = script_threads_ending();
				l.lock();
				waiters.remove(&w);
				if (ending) break;
			}
		}
		if (!value) { // The caller passed void.
			if (found) release_item(i);
		} else if (!subtype) memcpy(value, &i.number, engine->GetSizeOfPrimitiveType(subtype_id));
		else if (is_handle) *(void**)value = i.object;
		else if (found) {
			engine->AssignScriptObject(value, i.object, subtype);
			release_item(i);
		}
		return found;
	}
	bool dequeue(void* value) { return take(value, 0); }
	bool wait_dequeue(void* value) { return take(value, -1); }
	bool wait_dequeue_ms(void* value, unsigned int ms) { return take(value, ms); }
	void wake_up_all() {
		std::lock_guard<std::mutex> l(mutex);
		for (waiter* w : waiters) {
			w->woken = true;
			w->event.set();
		}
		waiters.clear();
	}
	void close() {
		std::lock_guard<std::mutex> l(mutex);
		closed = true;
		for (waiter* w : waiters) w->event.set();
		waiters.clear();
	}
	bool get_closed() {
		std::lock_guard<std::mutex> l(mutex);
		return closed;
	}
	void clear() {
		item_map old;
		{
			std::lock_guard<std::mutex> l(mutex);
			old.swap(items);
			count = 0;
		}
		for (const auto& p : old) {
			for (const item& i : p.second) release_item(i);
		}
	}
	unsigned int size() {
		std::lock_guard<std::mutex> l(mutex);
		return count;
	}
	bool empty() { return size() < 1; }
};
static thread_queue* thread_queue_factory(asITypeInfo* type) { return new thread_queue(type); }
// Decides whether a type can be used in a queue and whether such a queue can be part of a circular reference, with the same rules as array.
static bool thread_queue_template_callback(asITypeInfo* type, bool& dont_garbage_collect) {
	asIScriptEngine* engine = type->GetEngine();
	int id = type->GetSubTypeId();
	if (id == asTYPEID_VOID) return false;
	if (!(id & (asTYPEID_MASK_OBJECT | asTYPEID_OBJHANDLE))) {
		dont_garbage_collect = true;
		return true;
	}
	asITypeInfo* subtype = engine->GetTypeInfoById(id);
	const asQWORD flags = subtype->GetFlags();
	if (id & asTYPEID_OBJHANDLE) {
		dont_garbage_collect = !(flags & asOBJ_GC) && (!(flags & asOBJ_SCRIPT_OBJECT) || flags & asOBJ_NOINHERIT); // A class that derives from this one may be garbage collected.
		return true;
	}
	bool constructible = flags & asOBJ_VALUE && flags & asOBJ_POD;
	if (flags & asOBJ_VALUE) {
		for (uint32_t i = 0; i < subtype->GetBehaviourCount() && !constructible; i++) {
			asEBehaviours behaviour;
			asIScriptFunction* func = subtype->GetBehaviourByIndex(i, &behaviour);
			constructible = behaviour == asBEHAVE_CONSTRUCT && func->GetParamCount() == 0;
		}
	} else {
		for (uint32_t i = 0; i < subtype->GetFactoryCount() && !constructible; i++) constructible = subtype->GetFactoryByIndex(i)->GetParamCount() == 0;
	}
	if (!constructible) {
		engine->WriteMessage("thread_queue", 0, 0, asMSGTYPE_ERROR, format("The subtype '%s' can't be created without arguments, use a handle instead", std::string(engine->GetTypeDeclaration(id))).c_str());
		return false;
	}
	dont_garbage_collect = !(flags & asOBJ_GC);
	return true;
}

// Poco does support starting a thread by directly passing a function pointer and user data, but things like Poco's ThreadPool do not support this and so instead we opt to inherit from their Runnable class which is more unified and which works with all of Poco's multithreading mechanisms.
class script_runnable : public Runnable {
	asIScriptFunction* func;
	CScriptDictionary* args;
	Thread* thread; // May be null if started from a ThreadPool.
public:
	script_runnable(asIScriptFunction* func, CScriptDictionary* args, Thread* thread = nullptr) : func(func), args(args), thread(thread) {}
	void run() {
		bool failed = false;
		asIScriptContext* ctx = nullptr;
		if (!func) goto finish;
		ctx = g_script_engine->RequestContext();
		if (!ctx) goto finish;
		if (ctx->Prepare(func) < 0) goto finish;
		if (ctx->SetArgObject(0, args) < 0) goto finish;
		if (script_thread_execute(ctx) == asEXECUTION_EXCEPTION) failed = thread_exception_report(ctx);
	finish:
		if (ctx) g_script_engine->ReturnContext(ctx);
		if (args) args->Release();
		if (func) func->Release();
		if (thread) angelscript_refcounted_release<Thread>(thread);
		asThreadCleanup();
		if (failed) thread_exception_end_program();
		script_thread_end();
		delete this; // Poco wants us to keep these Runnable objects alive as long as the thread is running, meaning we must delete ourself from within the thread to avoid some other sort of cleanup machinery.
		return;
	}
};

// Calls start with a runnable for the given function, both references are released if it can't be started.
template <typename F> static void script_runnable_begin(asIScriptFunction* func, CScriptDictionary* args, Thread* thread, F&& start) {
	if (!func || !script_thread_begin()) { // No thread can be started when the program is ending, such as by the destructor of a global object.
		if (args) args->Release();
		if (func) func->Release();
		return;
	}
	if (thread) angelscript_refcounted_duplicate<Thread>(thread);
	script_runnable* runnable = new script_runnable(func, args, thread);
	try {
		start(*runnable);
	} catch (...) { // The thread is already running, or none is available.
		delete runnable;
		if (thread) angelscript_refcounted_release<Thread>(thread);
		if (args) args->Release();
		func->Release();
		script_thread_end();
		throw;
	}
}
void thread_begin(Thread* thread, asIScriptFunction* func, CScriptDictionary* args) {
	script_runnable_begin(func, args, thread, [&](Runnable& r) { thread->start(r); });
}
void pooled_thread_begin(ThreadPool* pool, asIScriptFunction* func, CScriptDictionary* args) {
	script_runnable_begin(func, args, nullptr, [&](Runnable& r) { pool->start(r); });
}
void pooled_thread_begin(ThreadPool* pool, asIScriptFunction* func, CScriptDictionary* args, const std::string& name) {
	script_runnable_begin(func, args, nullptr, [&](Runnable& r) { pool->start(r, name); });
}
void pooled_thread_begin(ThreadPool* pool, asIScriptFunction* func, CScriptDictionary* args, Thread::Priority priority) {
	script_runnable_begin(func, args, nullptr, [&](Runnable& r) { pool->startWithPriority(priority, r); });
}
void pooled_thread_begin(ThreadPool* pool, asIScriptFunction* func, CScriptDictionary* args, const std::string& name, Thread::Priority priority) {
	script_runnable_begin(func, args, nullptr, [&](Runnable& r) { pool->startWithPriority(priority, r, name); });
}

// STL atomics support (thanks @ethindp)!
template<typename...> inline constexpr bool always_false = false;
template <class T, typename... A> void atomics_construct(void* mem, A... args) {
	new (mem) T(args...);
}
template <class T> void atomics_destruct(T* obj) {
	obj->~T();
}
template<typename T> bool is_always_lock_free(T* obj) {
	return obj->is_always_lock_free;
}
template<typename T> void atomic_notify_one(T* obj) { obj->notify_one(); }
template<typename T> void atomic_notify_all(T* obj) { obj->notify_all(); }
template<typename atomic_type, typename T> T atomic_post_inc(atomic_type* obj) { return (*obj)++; }
template<typename atomic_type, typename T> T atomic_post_dec(atomic_type* obj) { return (*obj)--; }
template<typename T>
consteval const char* as_script_int_name() {
	static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool>);
	if constexpr(!std::is_floating_point_v<T>) {
	constexpr auto s = std::is_signed_v<T>;
	if	  constexpr (sizeof(T) == 1)
		return s ? "int8"  : "uint8";
	else if constexpr (sizeof(T) == 2)
		return s ? "int16" : "uint16";
	else if constexpr (sizeof(T) == 4)
		return s ? "int"   : "uint";
	else if constexpr (sizeof(T) == 8)
		return s ? "int64" : "uint64";
	else
		static_assert(always_false<T>, "value_type has no matching AngelScript primitive");
} else {
if (sizeof(T) == 4)
return "float";
else if (sizeof(T) == 8)
return "double";
else
static_assert(always_false<T>, "value_type has no matching AngelScript primitive");
}
}
template<typename atomic_type, typename divisible_type> void register_atomic_type(asIScriptEngine* engine, const std::string& type_name, const std::string& regular_type_name) {
	// The following functions are available on all atomic types
	engine->RegisterObjectType(type_name.c_str(), sizeof(atomic_type), asOBJ_VALUE | asOBJ_POD | asGetTypeTraits<atomic_type>());
	engine->RegisterObjectBehaviour(type_name.c_str(), asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(atomics_construct<atomic_type>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour(type_name.c_str(), asBEHAVE_DESTRUCT, "void f()", asFUNCTION(atomics_destruct<atomic_type>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type_name.c_str(), "bool is_lock_free() const", asMETHODPR(atomic_type, is_lock_free, () const noexcept, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("void store(%s val, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name).c_str(), asMETHODPR(atomic_type, store, (divisible_type, std::memory_order) noexcept, void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opAssign(%s val)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, operator=, (divisible_type) noexcept, divisible_type), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s load(memory_order order = MEMORY_ORDER_SEQ_CST) const", regular_type_name).c_str(), asMETHODPR(atomic_type, load, (std::memory_order) const noexcept, divisible_type), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opImplConv() const", regular_type_name).c_str(), asMETHODPR(atomic_type, operator divisible_type, () const noexcept, divisible_type), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s exchange(%s desired, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, exchange, (divisible_type, std::memory_order) noexcept, divisible_type), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("bool compare_exchange_weak(%s& expected, %s desired, memory_order success, memory_order failure)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, compare_exchange_weak, (divisible_type&, divisible_type, std::memory_order, std::memory_order) noexcept, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("bool compare_exchange_weak(%s& expected, %s desired, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, compare_exchange_weak, (divisible_type&, divisible_type, std::memory_order) noexcept, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("bool compare_exchange_strong(%s& expected, %s desired, memory_order success, memory_order failure)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, compare_exchange_strong, (divisible_type&, divisible_type, std::memory_order, std::memory_order) noexcept, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("bool compare_exchange_strong(%s& expected, %s desired, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, compare_exchange_strong, (divisible_type&, divisible_type, std::memory_order) noexcept, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod(type_name.c_str(), Poco::format("void wait(%s old, memory_order order = MEMORY_ORDER_SEQ_CST) const", regular_type_name).c_str(), asMETHODPR(atomic_type, wait, (divisible_type, std::memory_order) const noexcept, void), asCALL_THISCALL);
engine->RegisterObjectMethod(type_name.c_str(), "void notify_one()", asFUNCTION(atomic_notify_one<atomic_type>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type_name.c_str(), "void notify_all()", asFUNCTION(atomic_notify_all<atomic_type>), asCALL_CDECL_OBJFIRST);
	// Begin type-specific atomics
if constexpr((std::is_integral_v<divisible_type>
#ifdef __cpp_lib_atomic_float
		|| std::is_floating_point_v<divisible_type>
#endif
		) && !std::is_same_v<divisible_type, bool>) {
		engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s fetch_add(%s arg, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, fetch_add, (divisible_type, std::memory_order) noexcept, divisible_type), asCALL_THISCALL);
		engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s fetch_sub(%s arg, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, fetch_sub, (divisible_type, std::memory_order) noexcept, divisible_type), asCALL_THISCALL);
		#ifdef __cpp_lib_atomic_min_max // Only available in C++26 mode or later
		if constexpr(std::is_integral_v<divisible_type>) {
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s fetch_max(%s arg, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, fetch_max, (divisible_type, std::memory_order) noexcept, divisible_type), asCALL_THISCALL);
		engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s fetch_min(%s arg, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, fetch_min, (divisible_type, std::memory_order) noexcept, divisible_type), asCALL_THISCALL);
	}
		#endif
		engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opAddAssign(%s arg)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, operator+=, (divisible_type) noexcept, divisible_type), asCALL_THISCALL);
		engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opSubAssign(%s arg)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, operator-=, (divisible_type) noexcept, divisible_type), asCALL_THISCALL);
		if constexpr(std::is_integral_v<divisible_type>) {
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opPreInc()", regular_type_name).c_str(), asMETHODPR(atomic_type, operator++, () noexcept, divisible_type), asCALL_THISCALL);
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opPostInc()", regular_type_name).c_str(), asFUNCTION((atomic_post_inc<atomic_type, divisible_type>)), asCALL_CDECL_OBJFIRST);
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opPreDec()", regular_type_name).c_str(), asMETHODPR(atomic_type, operator--, () noexcept, divisible_type), asCALL_THISCALL);
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opPostDec()", regular_type_name).c_str(), asFUNCTION((atomic_post_dec<atomic_type, divisible_type>)), asCALL_CDECL_OBJFIRST);
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s fetch_and(%s arg, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, fetch_and, (divisible_type, std::memory_order) noexcept, divisible_type), asCALL_THISCALL);
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s fetch_or(%s arg, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, fetch_or, (divisible_type, std::memory_order) noexcept, divisible_type), asCALL_THISCALL);
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s fetch_xor(%s arg, memory_order order = MEMORY_ORDER_SEQ_CST)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, fetch_xor, (divisible_type, std::memory_order) noexcept, divisible_type), asCALL_THISCALL);
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opAndAssign(%s arg)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, operator&=, (divisible_type) noexcept, divisible_type), asCALL_THISCALL);
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opOrAssign(%s arg)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, operator|=, (divisible_type) noexcept, divisible_type), asCALL_THISCALL);
			engine->RegisterObjectMethod(type_name.c_str(), Poco::format("%s opXorAssign(%s arg)", regular_type_name, regular_type_name).c_str(), asMETHODPR(atomic_type, operator^=, (divisible_type) noexcept, divisible_type), asCALL_THISCALL);
		}
	}
	engine->RegisterObjectMethod(type_name.c_str(), "bool get_is_always_lock_free() property", asFUNCTION(is_always_lock_free<atomic_type>), asCALL_CDECL_OBJFIRST);
}

void RegisterAtomics(asIScriptEngine* engine) {
	// Memory order
	engine->RegisterEnum("memory_order");
	engine->RegisterEnumValue("memory_order", "MEMORY_ORDER_RELAXED", static_cast<std::underlying_type_t<std::memory_order>>(std::memory_order_relaxed));
	engine->RegisterEnumValue("memory_order", "MEMORY_ORDER_ACQUIRE", static_cast<std::underlying_type_t<std::memory_order>>(std::memory_order_acquire));
	engine->RegisterEnumValue("memory_order", "MEMORY_ORDER_RELEASE", static_cast<std::underlying_type_t<std::memory_order>>(std::memory_order_release));
	engine->RegisterEnumValue("memory_order", "MEMORY_ORDER_ACQ_REL", static_cast<std::underlying_type_t<std::memory_order>>(std::memory_order_acq_rel));
	engine->RegisterEnumValue("memory_order", "MEMORY_ORDER_SEQ_CST", static_cast<std::underlying_type_t<std::memory_order>>(std::memory_order_seq_cst));
	// Atomic flag
	engine->RegisterObjectType("atomic_flag", sizeof(std::atomic_flag), asOBJ_VALUE | asOBJ_POD | asGetTypeTraits<std::atomic_flag>());
	engine->RegisterObjectBehaviour("atomic_flag", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(atomics_construct<std::atomic_flag>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("atomic_flag", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(atomics_destruct<std::atomic_flag>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("atomic_flag", "void clear(memory_order order = MEMORY_ORDER_SEQ_CST)", asMETHODPR(std::atomic_flag, clear, (std::memory_order), void), asCALL_THISCALL);
	engine->RegisterObjectMethod("atomic_flag", "bool test(memory_order order = MEMORY_ORDER_SEQ_CST) const", asMETHODPR(std::atomic_flag, test, (std::memory_order) const noexcept, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("atomic_flag", "bool test_and_set(memory_order order = MEMORY_ORDER_SEQ_CST)", asMETHODPR(std::atomic_flag, test_and_set, (std::memory_order) noexcept, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("atomic_flag", "void wait(bool old, memory_order order = MEMORY_ORDER_SEQ_CST) const", asMETHODPR(std::atomic_flag, wait, (bool, std::memory_order) const noexcept, void), asCALL_THISCALL);
	engine->RegisterObjectMethod("atomic_flag", "void notify_one()", asMETHOD(std::atomic_flag, notify_one), asCALL_THISCALL);
	engine->RegisterObjectMethod("atomic_flag", "void notify_all()", asMETHOD(std::atomic_flag, notify_all), asCALL_THISCALL);
	register_atomic_type<std::atomic_int, int>(engine, "atomic_int", "int");
	register_atomic_type<std::atomic_uint, unsigned int>(engine, "atomic_uint", "uint");
	register_atomic_type<std::atomic_int8_t, int8_t>(engine, "atomic_int8", "int8");
	register_atomic_type<std::atomic_uint8_t, uint8_t>(engine, "atomic_uint8", "uint8");
	register_atomic_type<std::atomic_int16_t, int16_t>(engine, "atomic_int16", "int16");
	register_atomic_type<std::atomic_uint16_t, uint16_t>(engine, "atomic_uint16", "uint16");
	register_atomic_type<std::atomic_int32_t, int32_t>(engine, "atomic_int32", "int32");
	register_atomic_type<std::atomic_uint32_t, uint32_t>(engine, "atomic_uint32", "uint32");
	register_atomic_type<std::atomic_int64_t, int64_t>(engine, "atomic_int64", "int64");
	register_atomic_type<std::atomic_uint64_t, uint64_t>(engine, "atomic_uint64", "uint64");
	register_atomic_type<std::atomic_bool, bool>(engine, "atomic_bool", "bool");
#ifdef __cpp_lib_atomic_lock_free_type_aliases
	register_atomic_type<std::atomic_signed_lock_free, std::atomic_signed_lock_free::value_type>(engine, "atomic_signed_lock_free", as_script_int_name<std::atomic_signed_lock_free::value_type>());
	register_atomic_type<std::atomic_unsigned_lock_free, std::atomic_unsigned_lock_free::value_type>(engine, "atomic_unsigned_lock_free", as_script_int_name<std::atomic_unsigned_lock_free::value_type>());
#endif
	register_atomic_type<std::atomic<float>, float>(engine, "atomic_float", "float");
	register_atomic_type<std::atomic<double>, double>(engine, "atomic_double", "double");
	engine->RegisterGlobalFunction("void atomic_thread_fence(memory_order order)", asFUNCTION(std::atomic_thread_fence), asCALL_CDECL);
}

template <class T> void scoped_lock_construct(void* mem, T* mutex) {
	new (mem) ScopedLockWithUnlock<T>(*mutex);
}
template <class T> void scoped_lock_construct_ms(void* mem, T* mutex, unsigned int ms) {
	new (mem) ScopedLockWithUnlock<T>(*mutex, ms);
}
void scoped_rw_lock_construct(void* mem, RWLock* lock, bool write) {
	new (mem) ScopedRWLock(*lock, write);
}
void scoped_read_rw_lock_construct(void* mem, RWLock* lock) {
	new (mem) ScopedReadRWLock(*lock);
}
void scoped_write_rw_lock_construct(void* mem, RWLock* lock) {
	new (mem) ScopedWriteRWLock(*lock);
}
template <class T> void scoped_lock_destruct(ScopedLockWithUnlock<T>* mem) {
	mem->~ScopedLockWithUnlock<T>();
}
void scoped_rw_lock_destruct(ScopedRWLock* mem) {
	mem->~ScopedRWLock();
}
void scoped_read_rw_lock_destruct(ScopedReadRWLock* mem) {
	mem->~ScopedReadRWLock();
}
void scoped_write_rw_lock_destruct(ScopedWriteRWLock* mem) {
	mem->~ScopedWriteRWLock();
}
template <class T> void mutex_lock_ms(T* mutex, unsigned int ms) {
	mutex->lock(ms);
}
template <class T> bool mutex_try_lock_ms(T* mutex, unsigned int ms) {
	return mutex->tryLock(ms);
}
bool thread_sleep(unsigned int ms) {
	if (!Thread::current()) {
		if (thread_is_main()) main_thread_wait(ms, [](long step) {
			Thread::sleep(step);
			return false;
		});
		else Thread::sleep(ms);
		return true;
	}
	return Thread::trySleep(ms);
}
void thread_join(Thread* thread) {
	if (thread_is_main()) main_thread_wait(-1, [&](long step) { return thread->tryJoin(step); });
	else thread->join();
}
bool thread_try_join(Thread* thread, unsigned int ms) {
	if (thread_is_main()) return main_thread_wait(ms, [&](long step) { return thread->tryJoin(step); });
	return thread->tryJoin(ms);
}
void thread_pool_join_all(ThreadPool* pool) {
	auto wait_for_pool = [&](long step) {
		if (pool->used() < 1) return true;
		Thread::sleep(1);
		return false;
	};
	if (!thread_is_main() || main_thread_wait(-1, wait_for_pool)) pool->joinAll();
}
void event_wait(Event* event) {
	script_event_wait(*event, -1);
}
void event_wait_ms(Event* event, unsigned int ms) {
	if (!script_event_wait(*event, ms)) throw TimeoutException();
}
bool event_try_wait(Event* event, unsigned int ms) {
	return script_event_wait(*event, ms);
}
bool async_try_wait(async_result* result, unsigned int ms) {
	return thread_is_main() ? script_event_wait(result->progress, ms) : result->progress.tryWait(ms);
}

template <class T> void RegisterMutexType(asIScriptEngine* engine, const std::string& type) {
	angelscript_refcounted_register<T>(engine, type.c_str());
	if constexpr(std::is_same<T, NamedMutex>::value) engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ m(const string&in name)", type).c_str(), asFUNCTION((angelscript_refcounted_factory<T, const std::string&>)), asCALL_CDECL);
	else {
		engine->RegisterObjectBehaviour(type.c_str(), asBEHAVE_FACTORY, format("%s@ m()", type).c_str(), asFUNCTION(angelscript_refcounted_factory<T>), asCALL_CDECL);
		engine->RegisterObjectMethod(type.c_str(), _O("void lock(uint milliseconds)"), asFUNCTION(mutex_lock_ms<T>), asCALL_CDECL_OBJFIRST);
		engine->RegisterObjectMethod(type.c_str(), _O("bool try_lock(uint milliseconds)"), asFUNCTION(mutex_try_lock_ms<T>), asCALL_CDECL_OBJFIRST);
	}
	engine->RegisterObjectMethod(type.c_str(), _O("void lock()"), asMETHODPR(T, lock, (), void), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), _O("bool try_lock()"), asMETHODPR(T, tryLock, (), bool), asCALL_THISCALL);
	engine->RegisterObjectMethod(type.c_str(), _O("void unlock()"), asMETHOD(T, unlock), asCALL_THISCALL);
	engine->RegisterObjectType(format("%s_lock", type).c_str(), sizeof(ScopedLockWithUnlock<T>), asOBJ_VALUE | asGetTypeTraits<ScopedLock<T>>());
	engine->RegisterObjectBehaviour(format("%s_lock", type).c_str(), asBEHAVE_CONSTRUCT, format("void f(%s@ target)", type).c_str(), asFUNCTION(scoped_lock_construct<T>), asCALL_CDECL_OBJFIRST);
	if constexpr(!std::is_same<T, NamedMutex>::value) engine->RegisterObjectBehaviour(format("%s_lock", type).c_str(), asBEHAVE_CONSTRUCT, format("void f(%s@ target, uint milliseconds)", type).c_str(), asFUNCTION(scoped_lock_construct_ms<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour(format("%s_lock", type).c_str(), asBEHAVE_DESTRUCT, "void f()", asFUNCTION(scoped_lock_destruct<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(format("%s_lock", type).c_str(), _O("void unlock()"), asMETHOD(ScopedLockWithUnlock<T>, unlock), asCALL_THISCALL);
}

static std::thread::id g_main_thread_id;
bool thread_is_main() { return std::this_thread::get_id() == g_main_thread_id; }
void thread_set_main() { g_main_thread_id = std::this_thread::get_id(); }

void RegisterThreading(asIScriptEngine* engine) {
	thread_set_main();
	engine->RegisterEnum("thread_priority");
	engine->RegisterEnumValue("thread_priority", "THREAD_PRIORITY_LOWEST", Thread::Priority::PRIO_LOWEST);
	engine->RegisterEnumValue("thread_priority", "THREAD_PRIORITY_LOW", Thread::Priority::PRIO_LOW);
	engine->RegisterEnumValue("thread_priority", "THREAD_PRIORITY_NORMAL", Thread::Priority::PRIO_NORMAL);
	engine->RegisterEnumValue("thread_priority", "THREAD_PRIORITY_HIGH", Thread::Priority::PRIO_HIGH);
	engine->RegisterEnumValue("thread_priority", "THREAD_PRIORITY_HIGHEST", Thread::Priority::PRIO_HIGHEST);
	angelscript_refcounted_register<Thread>(engine, "thread");
	engine->RegisterGlobalFunction("bool get_thread_is_main() property", asFUNCTION(thread_is_main), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("uint thread_current_id()"), asFUNCTION(Thread::currentOsTid), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("void thread_yield()"), asFUNCTION(Thread::yield), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("bool thread_sleep(uint ms)"), asFUNCTION(thread_sleep), asCALL_CDECL);
	engine->RegisterGlobalFunction(_O("thread@+ get_thread_current() property"), asFUNCTION(Thread::current), asCALL_CDECL);
	engine->RegisterFuncdef(_O("void thread_callback(dictionary@ args)"));
	engine->RegisterObjectBehaviour(_O("thread"), asBEHAVE_FACTORY, _O("thread@ t()"), asFUNCTION(angelscript_refcounted_factory<Thread>), asCALL_CDECL);
	engine->RegisterObjectBehaviour(_O("thread"), asBEHAVE_FACTORY, _O("thread@ t(const string&in name)"), asFUNCTION((angelscript_refcounted_factory<Thread, const std::string&>)), asCALL_CDECL);
	engine->RegisterObjectMethod(_O("thread"), _O("int get_id() const property"), asMETHOD(Thread, id), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("thread"), _O("void set_priority(thread_priority priority) property"), asMETHOD(Thread, setPriority), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("thread"), _O("thread_priority get_priority() const property"), asMETHOD(Thread, getPriority), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("thread"), _O("void set_name(const string&in name) property"), asMETHOD(Thread, setName), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("thread"), _O("string get_name() const property"), asMETHOD(Thread, getName), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("thread"), _O("void join()"), asFUNCTION(thread_join), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("thread"), _O("bool join(uint ms)"), asFUNCTION(thread_try_join), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("thread"), _O("bool get_running() const property"), asMETHOD(Thread, isRunning), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("thread"), _O("void start(thread_callback@ routine, dictionary@ args = null)"), asFUNCTION(thread_begin), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("thread"), _O("void wake_up()"), asMETHOD(Thread, wakeUp), asCALL_THISCALL);
	RegisterMutexType<Mutex>(engine, "mutex");
	RegisterMutexType<FastMutex>(engine, "fast_mutex");
	RegisterMutexType<NamedMutex>(engine, "named_mutex");
	RegisterMutexType<SpinlockMutex>(engine, "spinlock_mutex");
	angelscript_refcounted_register<RWLock>(engine, "rw_lock");
	engine->RegisterObjectBehaviour(_O("rw_lock"), asBEHAVE_FACTORY, _O("rw_lock@ l()"), asFUNCTION(angelscript_refcounted_factory<RWLock>), asCALL_CDECL);
	engine->RegisterObjectMethod(_O("rw_lock"), _O("void read_lock()"), asMETHOD(RWLock, readLock), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("rw_lock"), _O("bool try_read_lock()"), asMETHOD(RWLock, tryReadLock), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("rw_lock"), _O("void write_lock()"), asMETHOD(RWLock, writeLock), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("rw_lock"), _O("bool try_write_lock()"), asMETHOD(RWLock, tryWriteLock), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("rw_lock"), _O("void unlock()"), asMETHOD(RWLock, unlock), asCALL_THISCALL);
	engine->RegisterObjectType("rw_scoped_lock", sizeof(ScopedRWLock), asOBJ_VALUE | asGetTypeTraits<ScopedRWLock>());
	engine->RegisterObjectBehaviour("rw_scoped_lock", asBEHAVE_CONSTRUCT, "void f(rw_lock@ lock, bool write)", asFUNCTION(scoped_rw_lock_construct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("rw_scoped_lock", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(scoped_rw_lock_destruct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectType("rw_read_lock", sizeof(ScopedReadRWLock), asOBJ_VALUE | asGetTypeTraits<ScopedReadRWLock>());
	engine->RegisterObjectBehaviour("rw_read_lock", asBEHAVE_CONSTRUCT, "void f(rw_lock@ target)", asFUNCTION(scoped_read_rw_lock_construct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("rw_read_lock", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(scoped_read_rw_lock_destruct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectType("rw_write_lock", sizeof(ScopedWriteRWLock), asOBJ_VALUE | asGetTypeTraits<ScopedWriteRWLock>());
	engine->RegisterObjectBehaviour("rw_write_lock", asBEHAVE_CONSTRUCT, "void f(rw_lock@ target)", asFUNCTION(scoped_write_rw_lock_construct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("rw_write_lock", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(scoped_write_rw_lock_destruct), asCALL_CDECL_OBJFIRST);
	engine->RegisterEnum("thread_event_type");
	engine->RegisterEnumValue("thread_event_type", "THREAD_EVENT_MANUAL_RESET", Event::EVENT_MANUALRESET);
	engine->RegisterEnumValue("thread_event_type", "THREAD_EVENT_AUTO_RESET", Event::EVENT_AUTORESET);
	angelscript_refcounted_register<Event>(engine, "thread_event");
	engine->RegisterObjectBehaviour("thread_event", asBEHAVE_FACTORY, "thread_event@ e(thread_event_type type = THREAD_EVENT_AUTO_RESET)", asFUNCTION((angelscript_refcounted_factory<Event, Event::EventType>)), asCALL_CDECL);
	engine->RegisterObjectMethod(_O("thread_event"), _O("void set()"), asMETHOD(Event, set), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("thread_event"), _O("void wait()"), asFUNCTION(event_wait), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("thread_event"), _O("void wait(uint ms)"), asFUNCTION(event_wait_ms), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("thread_event"), _O("bool try_wait(uint ms)"), asFUNCTION(event_try_wait), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("thread_event"), _O("void reset()"), asMETHOD(Event, reset), asCALL_THISCALL);
	angelscript_refcounted_register<ThreadPool>(engine, "thread_pool");
	engine->RegisterObjectBehaviour("thread_pool", asBEHAVE_FACTORY, format("thread_pool@ p(int min_capacity = 2, int max_capacity = 16, int idle_time = 60, int stack_size = %d)", POCO_THREAD_STACK_SIZE).c_str(), asFUNCTION((angelscript_refcounted_factory<ThreadPool, int, int, int, int>)), asCALL_CDECL);
	engine->RegisterObjectMethod("thread_pool", "void add_capacity(int modifier)", asMETHOD(ThreadPool, addCapacity), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_pool", "int get_capacity() const property", asMETHOD(ThreadPool, capacity), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_pool", "void set_stack_size(int size) property", asMETHOD(ThreadPool, setStackSize), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_pool", "int get_stack_size() const property", asMETHOD(ThreadPool, getStackSize), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_pool", "int get_used() const property", asMETHOD(ThreadPool, used), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_pool", "int get_allocated() const property", asMETHOD(ThreadPool, allocated), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_pool", "int get_available() const property", asMETHOD(ThreadPool, available), asCALL_THISCALL);
	engine->RegisterObjectMethod(_O("thread_pool"), _O("void start(thread_callback@ routine, dictionary@ args = null)"), asFUNCTIONPR(pooled_thread_begin, (ThreadPool*, asIScriptFunction*, CScriptDictionary*), void), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("thread_pool"), _O("void start(thread_callback@ routine, dictionary@ args, thread_priority priority)"), asFUNCTIONPR(pooled_thread_begin, (ThreadPool*, asIScriptFunction*, CScriptDictionary*, Thread::Priority), void), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("thread_pool"), _O("void start(thread_callback@ routine, dictionary@ args, const string&in name)"), asFUNCTIONPR(pooled_thread_begin, (ThreadPool*, asIScriptFunction*, CScriptDictionary*, const std::string&), void), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(_O("thread_pool"), _O("void start(thread_callback@ routine, dictionary@ args, const string&in name, thread_priority priority)"), asFUNCTIONPR(pooled_thread_begin, (ThreadPool*, asIScriptFunction*, CScriptDictionary*, const std::string&, Thread::Priority), void), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("thread_pool", "void stop_all()", asMETHOD(ThreadPool, stopAll), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_pool", "void join_all()", asFUNCTION(thread_pool_join_all), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("thread_pool", "void collect()", asMETHOD(ThreadPool, collect), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_pool", "const string& get_name() const property", asMETHOD(ThreadPool, name), asCALL_THISCALL);
	engine->RegisterGlobalFunction(_O("thread_pool& get_thread_pool_default() property"), asFUNCTION(ThreadPool::defaultPool), asCALL_CDECL);
	engine->RegisterObjectType("async<class T>", 0, asOBJ_REF | asOBJ_TEMPLATE);
	engine->RegisterObjectBehaviour("async<T>", asBEHAVE_FACTORY, "async<T>@ f(int&in)", asFUNCTION(async_unprepared_factory), asCALL_CDECL);
	std::string filler; // It would seem for now that the best way is to register as many factories as we support number of arguments+1, for a couple of reasons too long to explain in a comment.
	for (int i = 0; i < 16; i++) {
		filler += "const ?&in";
		engine->RegisterObjectBehaviour("async<T>", asBEHAVE_FACTORY, std::string(std::string("async<T>@ f(int&in, ") + filler + ")").c_str(), asFUNCTION(async_factory), asCALL_GENERIC);
		filler += ", ";
	}
	engine->RegisterObjectBehaviour("async<T>", asBEHAVE_ADDREF, "void f()", asMETHODPR(async_result, duplicate, () const, void), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("async<T>", asBEHAVE_RELEASE, "void f()", asMETHODPR(async_result, release, () const, void), asCALL_THISCALL);
	engine->RegisterObjectMethod("async<T>", "const T& get_value() property", asMETHOD(async_result, get_value), asCALL_THISCALL);
	engine->RegisterObjectMethod("async<T>", "bool get_complete() const property", asMETHOD(async_result, complete), asCALL_THISCALL);
	engine->RegisterObjectMethod("async<T>", "bool get_failed() const property", asMETHOD(async_result, failed), asCALL_THISCALL);
	engine->RegisterObjectMethod("async<T>", "string get_exception() const property", asMETHOD(async_result, get_exception), asCALL_THISCALL);
	engine->RegisterObjectMethod("async<T>", "void wait()", asMETHOD(async_result, wait), asCALL_THISCALL);
	engine->RegisterObjectMethod("async<T>", "bool try_wait(uint ms)", asFUNCTION(async_try_wait), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectType("thread_queue<class T>", 0, asOBJ_REF | asOBJ_GC | asOBJ_TEMPLATE);
	engine->RegisterObjectBehaviour("thread_queue<T>", asBEHAVE_TEMPLATE_CALLBACK, "bool f(int&in, bool&out)", asFUNCTION(thread_queue_template_callback), asCALL_CDECL);
	engine->RegisterObjectBehaviour("thread_queue<T>", asBEHAVE_FACTORY, "thread_queue<T>@ f(int&in)", asFUNCTION(thread_queue_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour("thread_queue<T>", asBEHAVE_ADDREF, "void f()", asMETHOD(thread_queue, add_ref), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("thread_queue<T>", asBEHAVE_RELEASE, "void f()", asMETHOD(thread_queue, release), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("thread_queue<T>", asBEHAVE_GETREFCOUNT, "int f()", asMETHOD(thread_queue, get_ref_count), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("thread_queue<T>", asBEHAVE_SETGCFLAG, "void f()", asMETHOD(thread_queue, set_gc_flag), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("thread_queue<T>", asBEHAVE_GETGCFLAG, "bool f()", asMETHOD(thread_queue, get_gc_flag), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("thread_queue<T>", asBEHAVE_ENUMREFS, "void f(int&in)", asMETHOD(thread_queue, enum_references), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("thread_queue<T>", asBEHAVE_RELEASEREFS, "void f(int&in)", asMETHOD(thread_queue, release_references), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "bool enqueue(const T&in value, int priority = 0)", asMETHOD(thread_queue, enqueue), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "bool dequeue(T&out value)", asMETHOD(thread_queue, dequeue), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "bool wait_dequeue(T&out value)", asMETHOD(thread_queue, wait_dequeue), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "bool wait_dequeue(T&out value, uint ms)", asMETHOD(thread_queue, wait_dequeue_ms), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "void wake_up_all()", asMETHOD(thread_queue, wake_up_all), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "void close()", asMETHOD(thread_queue, close), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "bool get_closed() const property", asMETHOD(thread_queue, get_closed), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "void clear()", asMETHOD(thread_queue, clear), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "uint size() const", asMETHOD(thread_queue, size), asCALL_THISCALL);
	engine->RegisterObjectMethod("thread_queue<T>", "bool empty() const", asMETHOD(thread_queue, empty), asCALL_THISCALL);
	RegisterAtomics(engine);
}
