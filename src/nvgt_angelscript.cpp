/* nvgt_angelscript.cpp - Angelscript integration code
 * This contains much of the code that revolves around Angelscript specifically. Random amounts of this code were initially taken from the Angelscript asrun and asbuild samples before being heavily modified for our purposes.
 * I wrote much of this at the beginning of nvgt's development and haven't touched it enough since, such that parts of this could definetly be cleaner.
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
#include "UI.h"
#include "network.h"
#include <atomic>
#include <exception>
#include <string>
#include <unordered_map>
#include <angelscript.h>
#include <Poco/DateTime.h>
#include <Poco/Environment.h>
#include <Poco/Exception.h>
#include <Poco/File.h>
#include <Poco/FileStream.h>
#include <Poco/Glob.h>
#include <Poco/Mutex.h>
#include <Poco/Path.h>
#include <Poco/Runnable.h>
#include <Poco/String.h>
#include <Poco/Thread.h>
#include <Poco/Timestamp.h>
#include <Poco/UnbufferedStreamBuf.h>
#include <zlib.h>
#include <Poco/Util/Application.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "nvgt_angelscript.h"
#include "asset_files.h"
#include "bundling.h"
#include "compression.h"
#include "cppmath.h"
#include "crypto.h"
#include "datastreams.h"
#include "events.h"
#include "graphics.h"
#include "hash.h"
#include "input.h"
#include "internet.h"
#include "layered_configuration.h"
#include "exception_text.h"
#include "last_error.h"
#include "library.h"
#include "map.h"
#include "misc_functions.h"
#include "nvgt.h"
#ifndef NVGT_USER_CONFIG
	#include "nvgt_config.h"
#else
	#include "../user/nvgt_config.h"
#endif
#include "nvgt_plugin.h"
#include "pack.h"
#include "pathfinder.h"
#include "plugin_verification.h"
#include "embedding.h"
#include "debug_adapter.h"
#include "combination.h"
#include "pocostuff.h"
#include "uuid.h"
#include "mail.h"
#include "random.h"
#include "jolt.h"
#include "script_reflection.h"
#include "script_permissions.h"
#include "scriptstuff.h"
#include "serialize.h"
#include "sound.h"
#include "system_fingerprint.h"
#include "threading.h"
#include "timestuff.h"
#include "tonesynth.h"
#include "tts.h"
#include "version.h"
#include "xplatform.h"

#ifndef NVGT_STUB
	#include "scriptbuilder.h"
	#include "debugger.h"
#endif
#include "scriptstdstring.h"
#include "print_func.h"
#include "scriptany.h"
#include "scriptarray.h"
#include "scriptdictionary.h"
#include "filesystem.h"
#include "scriptgrid.h"
#include "scripthandle.h"
#include "scripthelper.h"
#include "scriptmathcomplex.h"
#include "contextmgr.h"
#include "weakref.h"
#include "anticheat.h"
#ifndef NVGT_STUB
	int PragmaCallback(const std::string &pragmaText, CScriptBuilder &builder, void* reloading);
#endif
asIScriptContext* RequestContextCallback(asIScriptEngine *engine, void* /*param*/);
void ReturnContextCallback(asIScriptEngine *engine, asIScriptContext *ctx, void* /*param*/);
void ExceptionHandlerCallback(asIScriptContext *ctx, void* obj);

using namespace std;
using namespace Poco;
using namespace Poco::Util;

CContextMgr* g_ctx_mgr = nullptr;
#ifndef NVGT_STUB
	CDebugger* g_dbg = nullptr;
#endif
int g_bc_compression_level = 9;
static thread_local string g_last_exception_callstack;
static string get_last_exception_callstack() { return g_last_exception_callstack; }
vector<asIScriptContext*> g_ctx_pool;
Mutex g_ctx_pool_mutex;
vector<string> g_include_dirs;
vector<string> g_include_scripts;
std::string g_command_line;
CScriptArray* g_command_line_args = 0;
bool g_debug = true;         // Whether script has been compiled with extra debug information in the bytecode, true by default because source runs contain such information.
bool g_as_debug_break = false; // If the angelscript debugger is in use, user can ctrl+c to perform a manual break.
asIScriptEngine* g_script_engine = NULL;
int g_retcode = 0;
bool g_initialising_globals = true;
bool g_shutting_down = false;
std::string g_stub = "";
std::string g_scriptpath = "";
std::string g_platform = "auto";
bool g_make_console = false;
std::unordered_map<std::string, asITypeInfo*> g_type_info_cache;
Timestamp g_script_build_time;
unordered_map<string, string> g_system_namespaces;
vector<string> g_pending_plugins;
unsigned int g_script_reload_count = 0;
static bool g_script_can_reload = false; // Only while the entry points of the script run.
static bool g_script_reload_pending = false;
static const char* g_reloading_module_name = "nvgt_game (reloading)"; // The new version of the script until it takes over.
#ifndef NVGT_STUB
static string g_main_script_file, g_main_script_cwd; // Where the script was compiled, as the working directory can change later.
#endif

class NVGTBytecodeStream : public asIBinaryStream {
	unsigned char* content;
	z_stream zstr;
	int cursor;
	int written_size;
	int alloc_size;
	const int buffer_size = 32 * 1024;

public:
	NVGTBytecodeStream() {
		content = NULL;
		memset(&zstr, 0, sizeof(z_stream));
		zstr.data_type = -1;
		cursor = 0;
		written_size = 0;
		alloc_size = 0;
	}
	~NVGTBytecodeStream() {
		if (zstr.data_type == -1)
			return;
		#ifndef NVGT_STUB
		deflateEnd(&zstr);
		#else
		inflateEnd(&zstr);
		#endif
	}
	#ifndef NVGT_STUB
	int Write(const void* ptr, uint32_t size) {
		if (!content) {
			content = (unsigned char*)malloc(buffer_size);
			zstr.data_type = 0;
			deflateInit(&zstr, g_bc_compression_level);
			zstr.next_out = (Bytef*)content;
			cursor = 0;
			written_size = 0;
			alloc_size = buffer_size;
			zstr.avail_out = alloc_size;
		}
		written_size += size;
		if (written_size > alloc_size) {
			alloc_size *= 2;
			content = (unsigned char*)realloc(content, alloc_size);
			zstr.next_out = (Bytef*)(content + zstr.total_out);
			zstr.avail_out = alloc_size - zstr.total_out;
		}
		zstr.next_in = (Bytef*)ptr;
		zstr.avail_in = size;
		while (zstr.avail_in > 0)
			deflate(&zstr, Z_NO_FLUSH);
		cursor += size;
		return size;
	}
	#else
	int Write(const void* ptr, uint32_t size) {
		return -1;
	}
	#endif
	int Read(void* ptr, uint32_t size) {
		zstr.next_out = (Bytef*)ptr;
		zstr.avail_out = size;
		inflate(&zstr, Z_SYNC_FLUSH);
		cursor += size;
		return size;
	}
	void reset_cursor() {
		cursor = 0; // This storage area holds more than bytecode, and after extra non-bytecode data is read, we may need to reset the variable keeping track of the number of bytes read encase we need to use that information later for debugging angelscript bytecode load failures which only provide an offset of bytes read in the stream as debug info. We don't store our non-bytecode data at the end of the stream to avoid any imagined edgecase where Angelscript could read a few less bytes than it's written during compilation thus making such data inaccessible.
	}
	// Receives raw bytes read from a compiled executable for decryption and decompression.
	void set(unsigned char* code, int size) {
		written_size = angelscript_bytecode_decrypt(code, size, alloc_size);
		content = code;
		zstr.data_type = 0;
		inflateInit(&zstr);
		zstr.next_in = (Bytef*)content;
		zstr.avail_in = written_size;
	}
	#ifndef NVGT_STUB
	// ZLib compress and encrypt the bytecode for saving to a compiled binary. Encryption is handled by function angelscript_bytecode_encrypt in nvgt_config.h. If that function needs to change the size of the data, it should realloc() the data.
	int get(unsigned char** code) {
		if (zstr.avail_out < buffer_size) {
			alloc_size += buffer_size;
			zstr.avail_out += buffer_size;
			content = (unsigned char*)realloc(content, alloc_size);
		}
		zstr.next_out = (Bytef*)(content + zstr.total_out);
		deflate(&zstr, Z_FINISH);
		written_size = zstr.total_out;
		written_size = angelscript_bytecode_encrypt(content, written_size, alloc_size);
		*code = content;
		return written_size;
	}
	#endif
};
// Since we will likely want to store more in this encrypted data section than just bytecode, create a c++ iostream around the above class. If this had been written when I had more experience, the above class would be written around an existing iostream instead and indeed this is likely to happen at some point.
class nvgt_bytecode_stream_iostream_buf : public UnbufferedStreamBuf {
public:
	nvgt_bytecode_stream_iostream_buf(NVGTBytecodeStream *stream) : stream(stream) {}

private:
	int readFromDevice() {
		char c;
		if (stream->Read(&c, 1) != 1)
			return char_traits::eof();
		return char_traits::to_int_type(c); // A plain char would sign extend a 0xff byte into eof(), ending the stream partway through the header.
	}
	int writeToDevice(char c) { return stream->Write(&c, 1); }
	NVGTBytecodeStream* stream;
};
class nvgt_bytecode_stream_ios : public virtual std::ios {
public:
	nvgt_bytecode_stream_ios(NVGTBytecodeStream *stream) : _buf(stream) { poco_ios_init(&_buf); }
	nvgt_bytecode_stream_iostream_buf* rdbuf() { return &_buf; }

protected:
	nvgt_bytecode_stream_iostream_buf _buf;
};
class nvgt_bytecode_istream : public nvgt_bytecode_stream_ios, public std::istream {
public:
	nvgt_bytecode_istream(NVGTBytecodeStream *stream) : nvgt_bytecode_stream_ios(stream), std::istream(&_buf) {}
};
class nvgt_bytecode_ostream : public nvgt_bytecode_stream_ios, public std::ostream {
public:
	nvgt_bytecode_ostream(NVGTBytecodeStream *stream) : nvgt_bytecode_stream_ios(stream), std::ostream(&_buf) {}
};

static const string g_payload_signature = "NVGTcod2"; // Begins the encrypted data section, followed by the versions that produced it. Change the number at its end, which must stay one character, if anything but the bytecode is stored differently.
string g_script_messages_warn;
string g_script_messages_err;
string g_script_messages_line0;
string g_script_messages_info;
int g_script_messages_err_num;
void ShowAngelscriptMessages() {
	if (g_script_messages_err == "" && g_script_messages_warn == "" && g_script_messages_line0 == "")
		return;
	#ifdef _WIN32
	if (Util::Application::instance().config().hasOption("application.gui") && !Util::Application::instance().config().hasOption("application.silent")) {
		if (g_script_messages_err_num)
			info_box("Compilation error", "", (g_script_engine->GetEngineProperty(asEP_COMPILER_WARNINGS) == 2 ? g_script_messages_warn : "") + (g_script_messages_err != "" ? g_script_messages_err : g_script_messages_line0));
		else
			info_box("Compilation warnings", "", g_script_messages_warn);
	} else {
	#endif
		if (g_script_messages_err_num) message((g_script_engine->GetEngineProperty(asEP_COMPILER_WARNINGS) == 2 ? g_script_messages_warn : "") + (g_script_messages_err != "" ? g_script_messages_err : g_script_messages_line0), "Compilation error");
		else message(g_script_messages_warn, "Compilation warnings");
		#ifdef _WIN32
	} // endif gui
		#endif
	g_script_messages_err = g_script_messages_warn = g_script_messages_line0 = ""; // Clear out the message buffers such that only new messages will be displayed upon a second call to this function.
}

static thread_local script_message_scope::message_function* g_thread_message_function = nullptr;
static thread_local void* g_thread_message_param = nullptr;
script_message_scope::script_message_scope(message_function* function, void* param) : previous_function(g_thread_message_function), previous_param(g_thread_message_param), active(true) {
	g_thread_message_function = function;
	g_thread_message_param = param;
}
void script_message_scope::end() {
	if (!active) return;
	active = false;
	g_thread_message_function = previous_function;
	g_thread_message_param = previous_param;
}
void MessageCallback(const asSMessageInfo *msg, void* param) {
	if (g_thread_message_function) return g_thread_message_function(msg, g_thread_message_param);
	string type = "ERROR";
	if (msg->type == asMSGTYPE_WARNING)
		type = "WARNING";
	else if (msg->type == asMSGTYPE_INFORMATION)
		type = "INFO";
	else
		g_script_messages_err_num += 1;
	std::string buffer = format(Util::Application::instance().config().getString("application.compilation_message_template", "file: %s\r\nline: %u (%u)\r\n%s: %s\r\n") + "\r\n"s, string(msg->section), uint32_t(msg->row > 0 ? msg->row : 0), uint32_t(msg->col > 0 ? msg->col : 0), string(type), string(msg->message));
	if (msg->type == asMSGTYPE_INFORMATION)
		g_script_messages_info = buffer;
	else if (msg->type == asMSGTYPE_ERROR) {
		if (msg->row != 0)
			g_script_messages_err += g_script_messages_info + buffer;
		else
			g_script_messages_line0 += g_script_messages_info + buffer;
	} else
		g_script_messages_warn += g_script_messages_info + buffer;
}
// Whether an error can be printed, otherwise it must be shown in a dialog. A console without a window, which a console program gets when it is started by a service or by another program that captures its output, counts too as nobody might be there to close the dialog.
static bool errors_go_to_console() {
	#ifndef NVGT_STUB
	if (debug_adapter_active()) return true;
	#endif
	#ifdef _WIN32
	if (GetConsoleCP() != 0) return true;
	#endif
	return is_console_available();
}
static void end_after_thread_exception();
static std::atomic<bool> g_thread_exception_pending = false; // An exception that a thread didn't catch is waiting for the main thread to end the program.
void nvgt_line_callback(asIScriptContext *ctx, void* obj) {
	if (g_thread_exception_pending.load(std::memory_order_relaxed)) end_after_thread_exception();
	script_thread_line_callback(ctx);
	#ifndef NVGT_STUB
	if (g_dbg) {
		if (g_as_debug_break) {
			g_as_debug_break = false;
			cout << "user debug break" << endl;
			g_dbg->TakeCommands(ctx);
		}
		g_dbg->LineCallback(ctx);
	}
	#endif
	profiler_callback(ctx, obj);
}
#ifndef NVGT_STUB
int IncludeCallback(const char* filename, const char* sectionname, CScriptBuilder *builder, void* param) {
	builder->DefineWord("include"); // In scriptbuilder, #if has already been checked for the main section before it's #include directives are parsed, so if this word is set, we're certainly handling an include.
	#ifdef NVGT_MOBILE
	// Including scripts on mobile platforms that use content URIs and sandboxing is far from ideal, we're currently restricted to assets bundled with the NVGT runner which must be accessed via file_get_contents at this time.
	string include_text = file_get_contents(filename);
	if (!include_text.empty())
		return builder->AddSectionFromMemory(Path(filename).makeAbsolute().toString(Path::PATH_UNIX).c_str() + 1, include_text.c_str());
	#endif
	File include_file;
	try {
		Path include = Path(sectionname).parent().append(filename).makeAbsolute();
		include_file = include;
		if (include_file.exists() && include_file.isFile())
			return builder->AddSectionFromFile(include.toString().c_str());
		for (int i = 0; i < g_include_dirs.size(); i++) {
			include = Path(g_include_dirs[i]).append(filename).makeAbsolute();
			include_file = include;
			if (include_file.exists() && include_file.isFile())
				return builder->AddSectionFromFile(include.toString().c_str());
		}
	} catch (Exception &e) {
	} // Might be wildcards.
	try {
		set<string> includes;
		Glob::glob(Path(sectionname).parent().append(filename), includes, Glob::GLOB_DOT_SPECIAL | Glob::GLOB_FOLLOW_SYMLINKS | Glob::GLOB_CASELESS);
		if (includes.size() == 0)
			Glob::glob(Path(filename).makeAbsolute(), includes, Glob::GLOB_DOT_SPECIAL | Glob::GLOB_FOLLOW_SYMLINKS | Glob::GLOB_CASELESS);
		for (int i = 0; i < g_include_dirs.size(); i++) {
			if (includes.size() == 0)
				Glob::glob(Path(g_include_dirs[i]).append(filename), includes, Glob::GLOB_DOT_SPECIAL | Glob::GLOB_FOLLOW_SYMLINKS | Glob::GLOB_CASELESS);
		}
		for (const std::string &i : includes) {
			include_file = i;
			if (include_file.exists() && include_file.isFile())
				builder->AddSectionFromFile(i.c_str());
		}
		if (includes.size() > 0)
			return 1; // So that the below failure message won't execute.
	} catch (Exception &e) {
		#ifdef NVGT_LIBRARY
		builder->GetEngine()->WriteMessage(filename, 0, 0, asMSGTYPE_ERROR, exception_text(e).c_str());
		#else
		message(exception_text(e).c_str(), "exception while finding includes");
		#endif
	}
	builder->GetEngine()->WriteMessage(filename, 0, 0, asMSGTYPE_ERROR, Poco::format("unable to locate this include of %s", string(sectionname)).c_str());
	return -1;
}
#endif
void TranslateException(asIScriptContext *ctx, void* /*userParam*/) {
	try {
		throw;
	} catch (Exception &e) {
		set_last_error(e);
		ctx->SetException(exception_text(e).c_str());
	} catch (std::exception &e) {
		set_last_error(e);
		ctx->SetException(e.what());
	} catch (...) {
	}
}
static asIScriptContext* g_callback_ctx = nullptr; // The context running an entry point in callback mode, if any.
static std::atomic<bool> g_exit_pending = false; // exit() was called, and the functions that run after everything else such as on_exit() haven't started yet.
static void thread_exit(int retcode);
void Exit(int retcode = 0) {
	if (!thread_is_main()) return thread_exit(retcode);
	g_shutting_down = true;
	g_retcode = retcode;
	g_exit_pending = true;
	g_ctx_mgr->AbortAll();
	if (g_callback_ctx) g_callback_ctx->Abort(); // Callback mode runs its entry points outside of the context manager.
	if (asIScriptContext* ctx = asGetActiveContext()) ctx->Abort(); // Neither does the context manager know about the one that initializes the global variables.
}
void end_nested_call(asIScriptContext* ctx, bool new_context) {
	if (new_context) {
		if (ctx) g_script_engine->ReturnContext(ctx);
		ctx = asGetActiveContext();
	} else ctx->PopState();
	if (g_exit_pending && ctx) ctx->Abort(); // The script called exit(), but that only stopped the innermost call and not the code around it.
}
namespace {
void report_script_runtime_failure(asIScriptContext* ctx, int r, int& retcode);
void report_unhandled_exception(const string& exc);
}
static bool g_threads_end_program = false; // Whether an exception in a thread still ends the program, which is not the case before the script starts or once functions such as on_exit() are running.
void uncaught_exception_callback(asIScriptContext* ctx) { // The main function or a coroutine failed to catch an exception, which ends the program.
	if (g_shutting_down) return;
	#ifdef NVGT_LIBRARY
	if (!g_threads_end_program) return library_report_exception(GetExceptionInfo(ctx, true)); // Only this coroutine ends, there is no main function.
	#endif
	g_shutting_down = true; // So that callbacks which run while a message is displayed don't start more code.
	report_script_runtime_failure(ctx, asEXECUTION_EXCEPTION, g_retcode);
	Exit(g_retcode);
}
static std::atomic<bool> g_thread_exception_claimed = false; // Only the first one is reported, others are often a consequence of it.
static string g_thread_exception; // Belongs to the thread which claimed the above until g_thread_exception_pending is set, then to the main thread.
bool thread_exception_report(asIScriptContext* ctx) {
	#ifdef NVGT_LIBRARY
	if (!g_threads_end_program) {
		library_report_exception(GetExceptionInfo(ctx, true));
		return false;
	}
	#endif
	if (g_shutting_down || g_thread_exception_claimed.exchange(true)) return false;
	g_thread_exception = GetExceptionInfo(ctx, true);
	if (errors_go_to_console()) { // Do this right away, the main thread may be busy for a while or even waiting for something that this thread will no longer do.
		report_unhandled_exception(g_thread_exception);
		g_thread_exception.clear();
	}
	return true;
}
void thread_exception_end_program() { g_thread_exception_pending = true; }
static int g_thread_exit_code = -1; // Belongs to the same thread as the above.
#ifdef NVGT_LIBRARY
static thread_local int g_library_call_depth = 0; // How many calls from the program that embeds NVGT this thread is executing.
static thread_local bool g_library_thread_exit = false; // exit() was called by one of them. The main thread uses g_exit_pending instead.
static thread_local int g_library_thread_exit_code = 0;
#endif
static void thread_exit(int retcode) { // Called for exit() in a thread, the main thread does the rest because only it can use the context manager.
	#ifdef NVGT_LIBRARY
	if (g_library_call_depth > 0) {
		g_library_thread_exit = true;
		g_library_thread_exit_code = retcode;
	} else if (g_threads_end_program)
	#endif
	if (!g_shutting_down && !g_thread_exception_claimed.exchange(true)) {
		g_thread_exit_code = retcode;
		g_thread_exception_pending = true;
	}
	if (asIScriptContext* ctx = asGetActiveContext()) ctx->Abort();
}
static void end_after_thread_exception() {
	if (!g_threads_end_program || g_shutting_down || !thread_is_main() || !g_thread_exception_pending.exchange(false)) return;
	g_shutting_down = true; // As in uncaught_exception_callback.
	if (!g_thread_exception.empty()) report_unhandled_exception(g_thread_exception);
	Exit(g_thread_exit_code);
}
bool main_thread_must_end() {
	if (!g_thread_exception_pending.load(std::memory_order_relaxed)) return false; // Destructors that run after exit() can still wait.
	end_after_thread_exception();
	return thread_is_main() && !g_thread_exception_pending;
}
uint32_t GetTimeCallback() {
	return ticks();
}

// By default, NVGT tries to change the process's current working directory to something sane such as the script or executable's containing folder, the resources directory in a compiled MacOS app etc.
void auto_chdir() {
	LayeredConfiguration &config = Application::instance().config();
	#if defined(__ANDROID__) && defined(NVGT_STUB)
	const char* storage = SDL_GetAndroidInternalStoragePath(); // The only directory that belongs to the game. SDL also uses it for relative paths.
	if (storage) set_asset_root(storage);
	#elif !defined(NVGT_STUB)
	const string assets = config.has("app.asset_directory") ? Path(Path::forDirectory(config.getString("app.asset_directory"))).makeAbsolute().makeFile().toString() : "";
	#endif
	if (config.has("app.no_auto_chdir")) return;
	try {
		#ifndef NVGT_STUB
		// Try to change to the directory containing the selected script.
		ChDir(g_scriptpath);
		#elif defined(__APPLE__)
		// Change to the resources directory if a bundled app, else executable's current dir.
		if (Environment::has("MACOS_BUNDLED_APP")) ChDir(Path(config.getString("application.dir")).parent().pushDirectory("Resources").toString());
		else ChDir(config.getString("application.dir"));
		#elif !defined(NVGT_MOBILE)
		ChDir(config.getString("application.dir"));
		#elif defined(__ANDROID__)
		if (storage) ChDir(storage);
		#endif
		#ifndef NVGT_STUB
		if (!assets.empty()) set_asset_root(Path::current(), assets); // Makes a computer behave like Android, to test a game or NVGT itself.
		#endif
	} catch (...) {} // If it fails, so be it.
}

// A user may want to namespace an enntire NVGT subsystem, for example to replace it with a plugin, for code organization etc.
std::string get_system_namespace(const std::string& system) {
	if (g_system_namespaces.find(system) != g_system_namespaces.end()) return g_system_namespaces[system];
	else return "";
}
inline void system_namespace(const string& system = "") {
	g_script_engine->SetDefaultNamespace(get_system_namespace(system).c_str());
}

int PreconfigureEngine(asIScriptEngine* engine) {
	// This part of engine configuration happens right at program launch, where as everything else is deferred until after the script loads so that the script can influence how the engine is configured. Separation needed because for example a CScriptArray is created during command line argument processing at which time the array addon must have been registered.
	engine->SetMessageCallback(asFUNCTION(MessageCallback), 0, asCALL_CDECL);
	engine->SetTranslateAppExceptionCallback(asFUNCTION(TranslateException), 0, asCALL_CDECL);
	engine->SetEngineProperty(asEP_ALLOW_UNSAFE_REFERENCES, true);
	engine->SetEngineProperty(asEP_INIT_GLOBAL_VARS_AFTER_BUILD, false);
	engine->SetEngineProperty(asEP_MEMBER_INIT_MODE, 0);
	engine->SetEngineProperty(asEP_BOOL_CONVERSION_MODE, true);
	engine->SetEngineProperty(asEP_ENABLE_VALUE_TYPED_COMPOUND_PROPERTY_ACCESSORS, true); // Scoped SIMD types such as vector and aabb expose x/y/z through accessors, and scripts expect v.x += 1 to work.
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->BeginConfigGroup("core");
	RegisterStdString(engine);
	RegisterScriptAny(engine);
	RegisterScriptArray(engine, true);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("random");
	RegisterScriptRandom(engine); // Must be done here because functions in this module register array methods and that won't work after array template types are instantiated.
	engine->EndConfigGroup();
	engine->BeginConfigGroup("core:dictionary"); // The name of a group can only be used once, script_permissions.cpp ignores what follows the colon.
	RegisterStdStringUtils(engine);
	RegisterScriptDictionary(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("datastreams");
	RegisterScriptDatastreams(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("pack:interface");
	engine->RegisterObjectType("pack_interface", 0, asOBJ_REF);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("data:json");
	engine->RegisterObjectType("json_object", 0, asOBJ_REF);
	engine->RegisterObjectType("json_array", 0, asOBJ_REF);
	engine->RegisterObjectType("var", 0, asOBJ_REF);
	engine->EndConfigGroup();
	return 0;
}
// Registrations in the following function are usually done in alphabetical order, with some exceptions involving one subsystem depending on another. For example the internet subsystem registers functions that take timespans, meaning that timestuff gets registered before internet.
int ConfigureEngine(asIScriptEngine *engine) {
	engine->BeginConfigGroup("core:language");
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	RegisterScriptGrid(engine);
	RegisterScriptHandle(engine);
	RegisterScriptMath(engine);
	RegisterScriptMathComplex(engine);
	RegisterScriptCombination(engine);
	RegisterScriptWeakRef(engine);
	RegisterExceptionRoutines(engine);
	engine->RegisterGlobalFunction("string get_last_exception_call_stack() property", asFUNCTION(get_last_exception_callstack), asCALL_CDECL);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_TERMINAL);
	engine->BeginConfigGroup("terminal");
	Print::asRegister(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->BeginConfigGroup("physics");
	RegisterJolt(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_DATA);
	engine->BeginConfigGroup("compression");
	RegisterScriptCompression(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("crypto");
	RegisterScriptCrypto(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_DATA);
	engine->BeginConfigGroup("hash");
	RegisterScriptHash(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_INPUT);
	engine->BeginConfigGroup("input");
	RegisterInput(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("events");
	RegisterEvents(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("library");
	RegisterScriptLibrary(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("map");
	RegisterScriptMap(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("misc");
	RegisterMiscFunctions(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_NET);
	engine->BeginConfigGroup("network");
	RegisterScriptNetwork(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_SPEECH);
	engine->BeginConfigGroup("screen_reader");
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_FS);
	engine->BeginConfigGroup("pack");
	RegisterScriptPack(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_PATHFINDER);
	engine->BeginConfigGroup("pathfinder");
	RegisterScriptPathfinder(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->BeginConfigGroup("data");
	RegisterPocostuff(engine);
	RegisterUUID(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_DATA);
	engine->BeginConfigGroup("configuration");
	RegisterLayeredConfiguration(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->BeginConfigGroup("subscripting");
	RegisterScriptstuff(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_OS);
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->BeginConfigGroup("serialization");
	RegisterSerializationFunctions(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("system");
	RegisterXplatform(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_SOUND);
	engine->BeginConfigGroup("sound");
	system_namespace("sound");
	RegisterSoundsystem(engine);
	system_namespace();
	engine->EndConfigGroup();
	engine->BeginConfigGroup("tonesynth");
	RegisterScriptTonesynth(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_UNCLASSIFIED);
	engine->BeginConfigGroup("system_fingerprint");
	RegisterSystemFingerprintFunction(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_OS);
	engine->BeginConfigGroup("system:exit");
	engine->RegisterGlobalFunction("void exit(int retcode=0)", asFUNCTION(Exit), asCALL_CDECL);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("threading");
	RegisterThreading(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("time");
	RegisterScriptTimestuffCore(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("time:globals");
	RegisterScriptTimeGlobals(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("internet");
	RegisterInternet(engine);
	RegisterMail(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_FS);
	engine->BeginConfigGroup("filesystem");
	RegisterScriptFileSystemFunctions(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_SPEECH);
	engine->BeginConfigGroup("tts");
	RegisterTTSVoice(engine);
	engine->EndConfigGroup();
	engine->BeginConfigGroup("ui");
	RegisterGraphics(engine);
	RegisterUI(engine);
	engine->EndConfigGroup();
	g_ctx_mgr = new CContextMgr();
	g_ctx_mgr->SetGetTimeCallback(GetTimeCallback);
	g_ctx_mgr->SetExceptionCallback(uncaught_exception_callback);
	engine->BeginConfigGroup("program");
	RegisterUnsorted(engine);
	engine->EndConfigGroup();
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_UNCLASSIFIED);
	engine->BeginConfigGroup("coroutines");
	g_ctx_mgr->RegisterThreadSupport(engine);
	g_ctx_mgr->RegisterCoRoutineSupport(engine);
	engine->EndConfigGroup();
	engine->SetContextCallbacks(RequestContextCallback, ReturnContextCallback, 0);
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->BeginConfigGroup("anticheat");
	register_anticheat(engine);
	engine->EndConfigGroup();
	return 0;
}
#ifndef NVGT_STUB
// The following function translates various configuration options into Angelscript engine properties.
void ConfigureEngineOptions(asIScriptEngine *engine) {
	LayeredConfiguration &config = Application::instance().config();
	if (config.hasOption("scripting.allow_multiline_strings"))
		engine->SetEngineProperty(asEP_ALLOW_MULTILINE_STRINGS, true);
	if (config.hasOption("scripting.allow_unicode_identifiers"))
		engine->SetEngineProperty(asEP_ALLOW_UNICODE_IDENTIFIERS, true);
	if (config.hasOption("scripting.allow_implicit_handle_types"))
		engine->SetEngineProperty(asEP_ALLOW_IMPLICIT_HANDLE_TYPES, true);
	if (config.hasOption("scripting.disallow_empty_list_elements"))
		engine->SetEngineProperty(asEP_DISALLOW_EMPTY_LIST_ELEMENTS, true);
	if (config.hasOption("scripting.disallow_global_vars"))
		engine->SetEngineProperty(asEP_DISALLOW_GLOBAL_VARS, true);
	if (config.hasOption("scripting.disallow_value_assign_for_ref_type"))
		engine->SetEngineProperty(asEP_DISALLOW_VALUE_ASSIGN_FOR_REF_TYPE, true);
	if (config.hasOption("scripting.disable_integer_division"))
		engine->SetEngineProperty(asEP_DISABLE_INTEGER_DIVISION, true);
	if (config.hasOption("scripting.use_character_literals"))
		engine->SetEngineProperty(asEP_USE_CHARACTER_LITERALS, true);
	if (config.hasOption("scripting.ignore_duplicate_shared_interface"))
		engine->SetEngineProperty(asEP_IGNORE_DUPLICATE_SHARED_INTF, true);
	if (config.hasOption("scripting.private_prop_as_protected"))
		engine->SetEngineProperty(asEP_PRIVATE_PROP_AS_PROTECTED, true);
	if (config.hasOption("scripting.expand_default_array_to_template"))
		engine->SetEngineProperty(asEP_EXPAND_DEF_ARRAY_TO_TMPL, true);
	if (config.hasOption("scripting.require_enum_scope"))
		engine->SetEngineProperty(asEP_REQUIRE_ENUM_SCOPE, true);
	if (config.hasOption("scripting.do_not_optimize_bytecode"))
		engine->SetEngineProperty(asEP_OPTIMIZE_BYTECODE, false);
	if (config.hasOption("scripting.disable_bool_conversion_mode"))
		engine->SetEngineProperty(asEP_BOOL_CONVERSION_MODE, false);
	if (config.hasOption("scripting.disable_script_class_gc"))
		engine->SetEngineProperty(asEP_DISABLE_SCRIPT_CLASS_GC, true);
	if (config.hasOption("scripting.disable_foreach"))
		engine->SetEngineProperty(asEP_FOREACH_SUPPORT, false);
	engine->SetEngineProperty(asEP_MAX_NESTED_CALLS, config.getInt("scripting.max_nested_calls", 10000));
	engine->SetEngineProperty(asEP_MAX_STACK_SIZE, config.getInt("scripting.max_stack_size", 256 << 20)); // Without this limit and the next one, a function that calls itself forever would use up the memory of the computer.
	engine->SetEngineProperty(asEP_MAX_CALL_STACK_SIZE, config.getInt("scripting.max_call_stack_size", 100000));
	engine->SetEngineProperty(asEP_INIT_STACK_SIZE, config.getInt("scripting.init_stack_size", 4096));
	engine->SetEngineProperty(asEP_INIT_CALL_STACK_SIZE, config.getInt("scripting.init_call_stack_size", 10));
	engine->SetEngineProperty(asEP_PROPERTY_ACCESSOR_MODE, config.getInt("scripting.property_accessor_mode", 3));
	engine->SetEngineProperty(asEP_COMPILER_WARNINGS, config.getInt("scripting.compiler_warnings", 0)); // We must disable these by default for the sake of the megabytes of bgt code that exists.
	engine->SetEngineProperty(asEP_HEREDOC_TRIM_MODE, config.getInt("scripting.heredoc_trim_mode", 1));
	engine->SetEngineProperty(asEP_ALTER_SYNTAX_NAMED_ARGS, config.getInt("scripting.alter_syntax_named_args", 2));
	engine->SetEngineProperty(asEP_MEMBER_INIT_MODE, config.getInt("scripting.member_init_mode", 0));
	engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_CONSTRUCT, config.getInt("scripting.always_impl_default_construct", 0));
	engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY, config.getInt("scripting.always_impl_default_copy", 0));
	engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY_CONSTRUCT, config.getInt("scripting.always_impl_default_copy_construct", 0));
}
static void define_platform_words(CScriptBuilder& builder) {
	if (g_platform != "auto") builder.DefineWord(g_platform.c_str());
	if (g_platform.ends_with("_arm64")) {
		builder.DefineWord(g_platform.substr(0, g_platform.length() - 6).c_str());
		builder.DefineWord("arm64");
	}
	if (g_platform == "ios" || g_platform == "android") builder.DefineWord("mobile");
	else builder.DefineWord("desktop");
}
int CompileScript(asIScriptEngine *engine, const string &scriptFile) {
	g_pending_plugins.clear();
	Path global_include(Path(get_nvgt_executable_path()).parent().append("include"));
	g_include_dirs.push_back(global_include.toString());
	if (!g_debug)
		engine->SetEngineProperty(asEP_BUILD_WITHOUT_LINE_CUES, true);
	if (g_platform == "auto")
		determine_compile_platform(); // Insure that platform defines work whether compiling or executing a script.
	CScriptBuilder builder;
	builder.SetIncludeCallback(IncludeCallback, 0);
	builder.SetPragmaCallback(PragmaCallback, 0);
	if (builder.StartNewModule(engine, "nvgt_game") < 0)
		return -1;
	define_platform_words(builder);
	asIScriptModule *mod = builder.GetModule();
	if (mod)
		mod->SetAccessMask(NVGT_SUBSYSTEM_EVERYTHING);
	try {
		if (builder.AddSectionFromFile(scriptFile.c_str()) < 0)
			return -1;
		for (unsigned int i = 0; i < g_include_scripts.size(); i++) {
			if (builder.AddSectionFromFile(g_include_scripts[i].c_str()) < 0)
				return -1;
		}
		ConfigureEngineOptions(engine); // Again, as the script may have set some with #pragma config.
		if (ConfigureEngine(engine) < 0) return -1;
		for (const auto& plugin_name : g_pending_plugins) {
			string errmsg = "failed to load plugin";
			if (!load_nvgt_plugin(plugin_name, &errmsg)) {
				engine->WriteMessage(plugin_name.c_str(), -1, -1, asMSGTYPE_ERROR, errmsg.c_str());
				return -1;
			}
		}
		g_pending_plugins.clear();
		if (builder.BuildModule() < 0) {
			engine->WriteMessage(scriptFile.c_str(), 0, 0, asMSGTYPE_ERROR, "Script failed to build");
			return -1;
		}
		// Do not let the script compile if it contains no entry point.
		if (!mod)
			return -1;
		asIScriptFunction *func = mod->GetFunctionByDecl("int main()");
		if (!func)
			func = mod->GetFunctionByDecl("void main()");
		asIScriptFunction *iter_func = mod->GetFunctionByDecl("app_result app_iterate()");
		if (!iter_func)
			iter_func = mod->GetFunctionByDecl("bool app_iterate()");
		if (!func && !iter_func) {
			g_script_messages_info = "";
			engine->WriteMessage(scriptFile.c_str(), 0, 0, asMSGTYPE_ERROR, "No entry point found (expected 'int main()', 'void main()', 'app_result app_iterate()', or 'bool app_iterate()'.)");
			return -1;
		}
	} catch (Exception &e) {
		engine->WriteMessage(scriptFile.c_str(), 0, 0, asMSGTYPE_ERROR, exception_text(e).c_str());
		return -1;
	} catch (exception &e) {
		engine->WriteMessage(scriptFile.c_str(), 0, 0, asMSGTYPE_ERROR, e.what());
		return -1;
	}
	#ifndef NVGT_MOBILE
	g_main_script_file = Path(scriptFile).makeAbsolute().toString();
	g_main_script_cwd = Path::current();
	for (string& i : g_include_scripts) i = Path(i).makeAbsolute().toString();
	for (string& i : g_include_dirs) i = Path(i).makeAbsolute().toString();
	#endif
	return 0;
}
int SaveCompiledScript(asIScriptEngine *engine, unsigned char** output) {
	asIScriptModule *mod = engine->GetModule("nvgt_game", asGM_ONLY_IF_EXISTS);
	if (mod == 0)
		return -1;
	NVGTBytecodeStream codestream;
	nvgt_bytecode_ostream ostr(&codestream);
	BinaryWriter bw(ostr);
	bw.writeRaw(g_payload_signature);
	bw << NVGT_VERSION << string(asGetLibraryVersion()) << NVGT_VERSION_COMMIT_HASH;
	serialize_nvgt_plugins(bw);
	vector<string> warnings;
	write_plugin_libraries(bw, nvgt_get_plugin_libraries(warnings));
	for (const string& warning : warnings) engine->WriteMessage("", 0, 0, asMSGTYPE_WARNING, warning.c_str());
	bw << int(g_system_namespaces.size());
	for (const auto& ns : g_system_namespaces) bw << ns.first << ns.second;
	for (int i = 0; i < asEP_LAST_PROPERTY; i++)
		bw.write7BitEncoded(uint64_t(engine->GetEngineProperty(asEEngineProp(i))));
	bw << Timestamp().raw();
	bw << Application::instance().config().has("app.no_auto_chdir");
	if (mod->SaveByteCode(&codestream, !g_debug) < 0)
		return -1;
	return codestream.get(output);
}
#if !defined(NVGT_MOBILE) && !defined(NVGT_LIBRARY)
class CompileExecutableTask : public Runnable {
	// NVGT shows a status window as compilation is proceeding. That window must be pulled for events on the main thread so it won't hang, but compilation requires a lot of I/O. Thus we run compilation on a worker thread while the main thread pumps the status window and SDL events. Any dialogs shown during compilation (success message, install questions etc.) are dispatched to the main thread via SDL_RunOnMainThread inside nvgt_compilation_output::finalize().
	string script_file;
	asIScriptEngine* engine;
	SharedPtr<Thread> worker;
public:
	SharedPtr<nvgt_compilation_output> output;
	bool fail, isUI, quiet;
	CompileExecutableTask(asIScriptEngine *engine, const string &script_file) : fail(false), isUI(Util::Application::instance().config().has("application.gui")), quiet(Util::Application::instance().config().has("application.quiet") || Util::Application::instance().config().has("application.QUIET")), engine(engine), script_file(script_file), output(nvgt_init_compilation(script_file, false)) {}
	void run() {
		try {
			output->set_status("compiling...");
			if (CompileScript(g_script_engine, script_file.c_str()) < 0) { fail = true; return; }
			output->prepare();
			unsigned char* code = NULL;
			uint32_t code_size = SaveCompiledScript(engine, &code);
			if (code_size < 1) {
				engine->WriteMessage(script_file.c_str(), 0, 0, asMSGTYPE_ERROR, format("failed to retrieve bytecode while trying to compile %s", output->get_output_file()).c_str());
				fail = true;
				return;
			}
			output->write_payload(code, code_size);
			free(code);
			output->finalize();
		} catch (Exception &e) {
			if (!output->get_error_text().empty()) engine->WriteMessage(script_file.c_str(), 0, 0, asMSGTYPE_ERROR, format("failed to compile %s, %s, %s", output->get_output_file(), output->get_error_text(), exception_text(e)).c_str());
			else engine->WriteMessage(script_file.c_str(), 0, 0, asMSGTYPE_ERROR, format("failed to compile %s, %s", output->get_output_file(), exception_text(e)).c_str());
			fail = true;
		} catch (exception &e) {
			engine->WriteMessage(script_file.c_str(), 0, 0, asMSGTYPE_ERROR, format("failed to compile %s, %s", output->get_output_file(), string(e.what())).c_str());
			fail = true;
		}
	}
	bool next() {
		worker = new Thread();
		worker->start(*this);
		while (!worker->tryJoin(5)) {
			string status = output->get_status();
			if (!quiet && !status.empty()) {
				if (isUI) ShowNVGTWindow(status);
				else cout << status << endl;
			}
			if (isUI) refresh_window();
		}
		DestroyNVGTWindow();
		return !fail;
	}
};
#endif
int CompileExecutable(asIScriptEngine *engine, const string &scriptFile) {
	#if defined(NVGT_MOBILE) || defined(NVGT_LIBRARY)
	return -1; // Executable compilation is not supported on this platform, no need to compile this.
	#else
	if (g_platform == "auto") determine_compile_platform();
	if (g_platform == "auto") return -1; // Cannot compile for this platform.
	CompileExecutableTask t(engine, scriptFile);
	if (!t.next()) return -1;
	return 0;
	#endif // !NVGT_MOBILE
}
#else
static void report_load_error(const string& text) {
	if (errors_go_to_console()) fprintf(stderr, "%s\n", text.c_str());
	else alert("error", text);
}
int report_version_mismatch(const string& nvgt_version = "", const string& angelscript_version = "") {
	string built_with = nvgt_version.empty() ? "another version of NVGT" : format("NVGT %s (Angelscript %s)", nvgt_version, angelscript_version);
	string text = format("This program was compiled with %s, but the stub it was attached to belongs to NVGT %s (Angelscript %s). Use a compiler and stubs that come from the same build of NVGT, then compile the program again.", built_with, NVGT_VERSION, string(asGetLibraryVersion()));
	report_load_error(text);
	return -1;
}
int LoadCompiledScript(asIScriptEngine *engine, unsigned char* code, uint32_t size) {
	asIScriptModule *mod = engine->GetModule("nvgt_game", asGM_ALWAYS_CREATE);
	if (mod == 0)
		return -1;
	mod->SetAccessMask(NVGT_SUBSYSTEM_EVERYTHING);
	NVGTBytecodeStream codestream;
	codestream.set(code, size);
	nvgt_bytecode_istream istr(&codestream);
	BinaryReader br(istr);
	string signature(g_payload_signature.size(), '\0');
	br.readRaw(signature.data(), signature.size());
	if (signature != g_payload_signature) return report_version_mismatch();
	string nvgt_version, angelscript_version, commit_hash;
	br >> nvgt_version >> angelscript_version >> commit_hash;
	if (nvgt_version != NVGT_VERSION || angelscript_version != asGetLibraryVersion()) return report_version_mismatch(nvgt_version, angelscript_version);
	vector<string> plugins;
	vector<plugin_library> plugin_libraries;
	if (!read_serialized_nvgt_plugins(br, plugins) || !read_plugin_libraries(br, plugin_libraries)) return -1;
	int ns_count;
	br >> ns_count;
	for (int i = 0; i < ns_count; i++) {
		string k, v;
		br >> k >> v;
		g_system_namespaces[k] = v;
	}
	if (ConfigureEngine(engine) < 0) return -1;
	string verification_error;
	if (!verify_plugin_libraries(plugin_libraries, !all_of(plugins.begin(), plugins.end(), is_static_nvgt_plugin), verification_error)) {
		report_load_error(verification_error);
		return -1;
	}
	for (const string& name : plugins) { // Plugins are loaded after the engine is configured as they are when running from source, so that a plugin can register types depending on builtin ones such as those of the sound system.
		string errmsg = Poco::format("Unable to load %s, exiting.", name);
		if (!load_nvgt_plugin(name, &errmsg)) {
			report_load_error(errmsg);
			return -1;
		}
	}
	release_verified_plugin_libraries();
	for (int i = 0; i < asEP_LAST_PROPERTY; i++) {
		uint64_t val;
		br.read7BitEncoded(val);
		engine->SetEngineProperty(asEEngineProp(i), uintptr_t(val));
	}
	int64_t build_time;
	br >> build_time;
	g_script_build_time = build_time;
	bool no_auto_chdir;
	br >> no_auto_chdir;
	if (no_auto_chdir) Application::instance().config().setString("app.no_auto_chdir", "");
	codestream.reset_cursor(); // Angelscript can produce bytecode load failures as a result of user misconfigurations or bugs, and such failures only include an offset of bytes read maintained by Angelscript internally. The solution in such cases is to breakpoint NVGTBytecodeStream::Read if cursor is greater than the offset given, then one can get more debug info. For that to work, we make sure that the codestream's variable that tracks number of bytes written does not include the count of those written by engine properties, plugins etc. We could theoretically store such data at the end of the stream instead of the beginning and avoid this, but then we are trusting Angelscript to read exactly the number of bytes it's written, and since I don't know how much of a gamble that is, I opted for this instead.
	if (mod->LoadByteCode(&codestream, &g_debug) < 0) {
		if (commit_hash != NVGT_VERSION_COMMIT_HASH) engine->WriteMessage("", 0, 0, asMSGTYPE_ERROR, format("This program was compiled by a build of NVGT from commit %s, but the stub it was attached to was built from commit %s. Use a compiler and stubs that come from the same build.", commit_hash, NVGT_VERSION_COMMIT_HASH).c_str());
		return -1;
	}
	// engine->SetEngineProperty(asEP_PROPERTY_ACCESSOR_MODE, 2);
	return 0;
}
int LoadCompiledExecutable(asIScriptEngine *engine) {
	FileInputStream fs(get_data_location());
	BinaryReader br(fs);
	uint32_t data_location, code_size;
	#ifdef _WIN32
	fs.seekg(60);
	// READ the PE header location
	DWORD header_location;
	br >> header_location;
	fs.seekg(header_location);
	uint32_t sig;
	br >> sig;
	if (sig != IMAGE_NT_SIGNATURE)
		return -1;
	IMAGE_FILE_HEADER ih;
	br.readRaw(reinterpret_cast<char*>(&ih), sizeof(IMAGE_FILE_HEADER));
	// Skip the optional header
	fs.seekg(ih.SizeOfOptionalHeader, ios::cur);
	DWORD offset = 0;
	for (int i = 0; i < ih.NumberOfSections; i++) {
		IMAGE_SECTION_HEADER sh;
		br.readRaw(reinterpret_cast<char*>(&sh), sizeof(IMAGE_SECTION_HEADER));
		if (sh.PointerToRawData + sh.SizeOfRawData > offset)
			offset = sh.PointerToRawData + sh.SizeOfRawData;
	}
	data_location = offset;
	#else
	fs.seekg(-4, std::ios::end);
	br >> data_location;
	#endif
	fs.seekg(data_location);
	if (!load_embedded_packs(br)) return -1;
	br.read7BitEncoded(code_size);
	code_size ^= NVGT_BYTECODE_NUMBER_XOR;
	const std::streamoff code_start = fs.tellg();
	fs.seekg(0, std::ios::end);
	if (code_start < 0 || code_size > fs.tellg() - code_start) return report_version_mismatch(); // The number is hidden with a value that can differ between builds.
	fs.seekg(code_start);
	unsigned char* code = (unsigned char*)malloc(code_size);
	br.readRaw((char*)code, code_size);
	fs.close();
	int r = LoadCompiledScript(engine, code, code_size);
	free(code);
	return r;
}
#endif
int g_callback_mode_cli = -1;

namespace {
void report_unhandled_exception(const string& exc);
struct nvgt_entry_points {
	asIScriptFunction* main_func = nullptr;
	asIScriptFunction* init_func = nullptr;
	asIScriptFunction* iter_func = nullptr;
	asIScriptFunction* event_func = nullptr;
	asIScriptFunction* quit_func = nullptr;
	bool use_callbacks = false;
};

bool resolve_entry_points(asIScriptModule* mod, nvgt_entry_points& ep, string& err) {
	ep.main_func = mod->GetFunctionByDecl("int main()");
	if (!ep.main_func) ep.main_func = mod->GetFunctionByDecl("void main()");
	ep.iter_func = mod->GetFunctionByDecl("app_result app_iterate()");
	if (!ep.iter_func) ep.iter_func = mod->GetFunctionByDecl("bool app_iterate()");
	ep.init_func = mod->GetFunctionByDecl("app_result app_init()");
	if (!ep.init_func) ep.init_func = mod->GetFunctionByDecl("bool app_init()");
	if (!ep.init_func) ep.init_func = mod->GetFunctionByDecl("void app_init()");
	ep.event_func = mod->GetFunctionByDecl("app_result app_event(uint32)");
	if (!ep.event_func) ep.event_func = mod->GetFunctionByDecl("void app_event(uint32)");
	ep.quit_func = mod->GetFunctionByDecl("void app_quit(app_result)");
	if (!ep.quit_func) ep.quit_func = mod->GetFunctionByDecl("void app_quit()");

	int mode_pref = g_callback_mode_cli;
	if (mode_pref < 0) {
		LayeredConfiguration& cfg = Util::Application::instance().config();
		if (cfg.has("app.callback_mode")) mode_pref = cfg.getBool("app.callback_mode", false) ? 1 : 0;
	}
	if (mode_pref == 1) {
		if (!ep.iter_func) {
			err = "Callback mode enabled, but no 'app_result app_iterate()' or 'bool app_iterate()' entry point was found.";
			return false;
		}
		ep.use_callbacks = true;
		return true;
	}
	if (mode_pref == 0) {
		if (!ep.main_func) {
			err = "Legacy mode enabled, but no 'int main()' or 'void main()' entry point was found.";
			return false;
		}
		ep.use_callbacks = false;
		return true;
	}
	// Auto mode: prefer legacy main() if defined (backwards compatibility), otherwise use SDL callback mode.
	if (ep.main_func) {
		ep.use_callbacks = false;
		return true;
	}
	if (ep.iter_func) {
		ep.use_callbacks = true;
		return true;
	}
	err = "No entry point found (expected 'int main()', 'void main()', 'app_result app_iterate()', or 'bool app_iterate()'.)";
	return false;
}

struct nvgt_sdl_callback_state {
	asIScriptEngine* engine = nullptr;
	nvgt_entry_points ep;
	int retcode = 0;
};

nvgt_sdl_callback_state* g_active_callback_state = nullptr;

// Puts the new version of the script in the place of the old one, which must not be running anymore. Returns false if there is none or it can't be done, in which case retcode isn't 0.
bool switch_to_reloaded_script(asIScriptEngine* engine, nvgt_entry_points& ep, int& retcode) {
	if (!g_script_reload_pending) return false;
	g_script_reload_pending = false;
	asIScriptModule* from = engine->GetModule("nvgt_game", asGM_ONLY_IF_EXISTS);
	asIScriptModule* to = engine->GetModule(g_reloading_module_name, asGM_ONLY_IF_EXISTS);
	string err;
	nvgt_entry_points new_ep;
	if (!from || !to || !resolve_entry_points(to, new_ep, err)) return false; // Something else has discarded it.
	if (!pause_script_threads(1000)) {
		report_unhandled_exception("The script can't be reloaded, as threads still run its old version.");
		retcode = -1;
		return false;
	}
	script_module_copy_globals(from, to);
	script_module_rebind_imports("nvgt_game", to);
	from->Discard();
	to->SetName("nvgt_game");
	resume_script_threads();
	g_script_reload_count++;
	ep = new_ep;
	return true;
}

void report_unhandled_exception(const string& exc) {
	#ifdef NVGT_LIBRARY
	return library_report_exception(exc); // Never a dialog or output in somebody else's program.
	#endif
	if (errors_go_to_console()) {
		if (!Util::Application::instance().config().hasOption("application.QUIET")) fprintf(stderr, "unhandled exception\n%s\n", exc.c_str());
	} else if (question("unhandled exception", exc + "\r\nCopy to clipboard?", false, SDL_MESSAGEBOX_ERROR) == 1) ClipboardSetText(exc);
}

void report_script_runtime_failure(asIScriptContext* ctx, int r, int& retcode) {
	bool console = errors_go_to_console(), silent = Util::Application::instance().config().hasOption("application.QUIET");
	if (r == asEXECUTION_EXCEPTION) {
		report_unhandled_exception(GetExceptionInfo(ctx, true));
		retcode = -1;
	} else if (r == asEXECUTION_ABORTED) {
		retcode = g_retcode;
	} else {
		#ifdef NVGT_LIBRARY
		library_report_exception("script terminated unexpectedly");
		#else
		if (console) {
			if (!silent) fputs("script terminated unexpectedly\n", stderr);
		} else alert("script terminated", "script terminated unexpectedly");
		#endif
		retcode = -1;
	}
}

int execute_callback(asIScriptContext* ctx) {
	asIScriptContext* outer = g_callback_ctx; // SDL can deliver an event while another entry point is running.
	g_callback_ctx = ctx;
	g_ctx_mgr->AttachContext(ctx); // So that create_coroutine() and yield() work, iterate runs the coroutines.
	int r = ctx->Execute();
	g_callback_ctx = outer;
	return r;
}

SDL_AppResult exit_callback_result(nvgt_sdl_callback_state* state) {
	state->retcode = g_retcode;
	return g_retcode == 0 ? SDL_APP_SUCCESS : SDL_APP_FAILURE;
}

SDL_AppResult invoke_callback_result(nvgt_sdl_callback_state* state, asIScriptFunction* fn, bool has_u32_arg = false, uint32_t u32_arg = 0) {
	if (g_shutting_down) return exit_callback_result(state); // exit() was called from a coroutine, a nested call or another entry point.
	if (!fn) return SDL_APP_CONTINUE;
	asIScriptContext* ctx = state->engine->RequestContext();
	if (!ctx) {
		state->retcode = -1;
		return SDL_APP_FAILURE;
	}
	if (ctx->Prepare(fn) < 0) {
		state->engine->ReturnContext(ctx);
		state->retcode = -1;
		return SDL_APP_FAILURE;
	}
	if (has_u32_arg) ctx->SetArgDWord(0, u32_arg);
	int r = execute_callback(ctx);
	SDL_AppResult app_res = SDL_APP_CONTINUE;
	if (r != asEXECUTION_FINISHED) {
		report_script_runtime_failure(ctx, r, state->retcode);
		app_res = (r == asEXECUTION_ABORTED && state->retcode == 0) ? SDL_APP_SUCCESS : SDL_APP_FAILURE;
	} else if (g_shutting_down) {
		app_res = exit_callback_result(state);
	} else {
		int ret_id = fn->GetReturnTypeId();
		if (ret_id == asTYPEID_VOID) {
			app_res = SDL_APP_CONTINUE;
		} else if (ret_id == asTYPEID_BOOL) {
			app_res = ctx->GetReturnByte() ? SDL_APP_CONTINUE : SDL_APP_SUCCESS;
		} else {
			uint32_t val = ctx->GetReturnDWord();
			if (val == SDL_APP_SUCCESS) app_res = SDL_APP_SUCCESS;
			else if (val == SDL_APP_FAILURE) {
				app_res = SDL_APP_FAILURE;
				state->retcode = 1;
			} else app_res = SDL_APP_CONTINUE;
		}
	}
	state->engine->ReturnContext(ctx);
	return app_res;
}

SDL_AppResult SDLCALL nvgt_sdl_app_init(void** appstate, int argc, char* argv[]) {
	*appstate = g_active_callback_state;
	nvgt_sdl_callback_state* state = g_active_callback_state;
	if (!state) return SDL_APP_FAILURE;
	return invoke_callback_result(state, state->ep.init_func);
}

SDL_AppResult SDLCALL nvgt_sdl_app_event(void* appstate, SDL_Event* event) {
	nvgt_sdl_callback_state* state = static_cast<nvgt_sdl_callback_state*>(appstate);
	if (!state || !event) return SDL_APP_CONTINUE;
	if (!nvgt_callback_event(event)) return SDL_APP_CONTINUE;
	if (state->ep.event_func) {
		return invoke_callback_result(state, state->ep.event_func, true, static_cast<uint32_t>(event->type));
	}
	if (event->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;
	return SDL_APP_CONTINUE;
}

SDL_AppResult SDLCALL nvgt_sdl_app_iterate(void* appstate) {
	nvgt_sdl_callback_state* state = static_cast<nvgt_sdl_callback_state*>(appstate);
	if (!state) return SDL_APP_FAILURE;
	nvgt_callback_frame_begin();
	if (g_gc_mode == 2) garbage_collect_action();
	if (g_thread_exception_pending) end_after_thread_exception();
	int coroutines = g_ctx_mgr ? g_ctx_mgr->ExecuteScripts() : 0;
	if (g_script_reload_pending && !coroutines && !g_shutting_down && !g_callback_ctx && !asGetActiveContext()) {
		switch_to_reloaded_script(state->engine, state->ep, state->retcode);
		if (state->retcode) {
			nvgt_callback_frame_end();
			return SDL_APP_FAILURE;
		}
	}
	SDL_AppResult res = invoke_callback_result(state, state->ep.iter_func);
	nvgt_callback_frame_end();
	return res;
}

void SDLCALL nvgt_sdl_app_quit(void* appstate, SDL_AppResult result) {
	nvgt_sdl_callback_state* state = static_cast<nvgt_sdl_callback_state*>(appstate);
	if (!state || !state->ep.quit_func) return;
	asIScriptContext* ctx = state->engine->RequestContext();
	if (!ctx) return;
	g_exit_pending = false;
	if (ctx->Prepare(state->ep.quit_func) >= 0) {
		if (state->ep.quit_func->GetParamCount() == 1) ctx->SetArgDWord(0, static_cast<uint32_t>(result));
		int r = execute_callback(ctx);
		if (r != asEXECUTION_FINISHED) report_script_runtime_failure(ctx, r, state->retcode);
	}
	state->engine->ReturnContext(ctx);
}

int run_app_callbacks() {
	#ifdef SDL_PLATFORM_IOS
	// SDL_EnterAppMainCallbacks returns at once on iOS and carries on from the system's run loop, after our caller has already torn the script engine down. Drive the callbacks here instead, as SDL does on other platforms.
	void* appstate = nullptr;
	SDL_AppResult res = nvgt_sdl_app_init(&appstate, 0, nullptr);
	while (res == SDL_APP_CONTINUE) {
		uint64_t frame_start = SDL_GetTicksNS();
		SDL_Event event;
		while (res == SDL_APP_CONTINUE && SDL_PollEvent(&event)) res = nvgt_sdl_app_event(appstate, &event);
		if (res == SDL_APP_CONTINUE) res = nvgt_sdl_app_iterate(appstate);
		// The system's display used to pace this. Don't drain the battery when the script never waits.
		const char* rate_hint = SDL_GetHint(SDL_HINT_MAIN_CALLBACK_RATE);
		double rate = rate_hint ? SDL_atof(rate_hint) : 0;
		uint64_t frame = uint64_t(SDL_NS_PER_SECOND / (rate > 0 ? rate : 60)), elapsed = SDL_GetTicksNS() - frame_start;
		if (res == SDL_APP_CONTINUE && elapsed < frame) SDL_DelayNS(frame - elapsed);
	}
	nvgt_sdl_app_quit(appstate, res);
	return res == SDL_APP_FAILURE ? 1 : 0;
	#else
	return SDL_EnterAppMainCallbacks(0, nullptr, nvgt_sdl_app_init, nvgt_sdl_app_iterate, nvgt_sdl_app_event, nvgt_sdl_app_quit);
	#endif
}
} // namespace

static int end_script(asIScriptEngine* engine, asIScriptModule* mod, int retcode) {
	if (!stop_script_threads()) return retcode; // A thread may still use any of this, the process is about to end without cleaning up.
	if (g_ctx_mgr) {
		delete g_ctx_mgr;
		g_ctx_mgr = 0;
	}
	g_ctx_pool.clear();
	mod->Discard();
	engine->GarbageCollect();
	return retcode;
}

int ExecuteScript(asIScriptEngine *engine, const string &scriptFile) {
	auto_chdir();
	asIScriptModule *mod = engine->GetModule("nvgt_game", asGM_ONLY_IF_EXISTS);
	if (!mod)
		return -1;
	mod->SetAccessMask(NVGT_SUBSYSTEM_EVERYTHING);
	nvgt_entry_points ep;
	string entry_err;
	if (!resolve_entry_points(mod, ep, entry_err)) {
		g_script_messages_info = "";
		engine->WriteMessage(scriptFile.c_str(), 0, 0, asMSGTYPE_ERROR, entry_err.c_str());
		return -1;
	}
	g_app_callback_mode = ep.use_callbacks;
	asIScriptFunction *prefunc = mod->GetFunctionByDecl("bool preglobals()");
	asIScriptContext *ctx = engine->RequestContext();
	if (!ctx)
		return -1;
	g_threads_end_program = true;
	if (prefunc) {
		int r = ctx->Prepare(prefunc);
		if (r >= 0) r = ctx->Execute();
		if (r != asEXECUTION_FINISHED) {
			int retcode = -1;
			if (r >= 0) report_script_runtime_failure(ctx, r, retcode); // Sets retcode to that of exit() if it was called.
			engine->ReturnContext(ctx);
			return retcode;
		}
		if (!ctx->GetReturnByte()) {
			engine->ReturnContext(ctx);
			return 0;
		}
		engine->ReturnContext(ctx);
	} else {
		engine->ReturnContext(ctx);
	}
	int globals_result = mod->ResetGlobalVars(0);
	if (g_exit_pending) {
		// exit() was called or a thread failed. on_exit() isn't run, it could for example overwrite saved settings with those of variables that have no value yet.
		g_exit_pending = g_threads_end_program = false;
		g_script_messages_err = g_script_messages_line0 = ""; // Angelscript complains that a variable could not be initialized.
		return end_script(engine, mod, g_retcode);
	}
	if (globals_result < 0) {
		// In this case any extra information is printed as an info message, we usually filter those out.
		g_script_messages_err += g_script_messages_info;
		return -1;
	}
	ShowAngelscriptMessages(); // Display any warnings or extra info if the user has asked for it.
	g_initialising_globals = false;
	int retcode = 0;
	#ifndef NVGT_STUB
	debug_adapter_main_begin();
	#endif
	g_script_can_reload = true;
	if (ep.use_callbacks) {
		nvgt_sdl_callback_state state;
		state.engine = engine;
		state.ep = ep;
		state.retcode = 0;
		g_active_callback_state = &state;
		int r = run_app_callbacks();
		g_active_callback_state = nullptr;
		g_ctx_mgr->AbortAll(); // Coroutines end with the app, and a context that is still suspended can't be returned to the pool.
		retcode = state.retcode != 0 ? state.retcode : r; // SDL itself can fail to start, without calling any of ours.
	} else for (;;) {
		asIScriptFunction *func = ep.main_func;
		ctx = g_ctx_mgr->AddContext(engine, func, true);
		#ifndef NVGT_STUB
		if (g_dbg && !debug_adapter_active()) {
			cout << "Debugging, waiting for commands. Type 'h' for help." << endl;
			g_dbg->TakeCommands(ctx);
		}
		#endif
		while (g_ctx_mgr->ExecuteScripts()) main_thread_must_end(); // All coroutines may be sleeping.
		if (g_thread_exception_pending) end_after_thread_exception(); // The main function may have been waiting for the thread and returned right after that.
		int r = ctx->GetState();
		if (g_shutting_down) retcode = g_retcode; // exit() was called or an exception wasn't caught, by the main function or by a coroutine.
		else if (r != asEXECUTION_FINISHED) {
			report_script_runtime_failure(ctx, r, retcode);
		} else {
			if (func->GetReturnTypeId() == asTYPEID_INT32)
				retcode = *(int*)ctx->GetAddressOfReturnValue();
			else
				retcode = 0;
		}
		g_ctx_mgr->DoneWithContext(ctx);
		if (g_shutting_down || r != asEXECUTION_FINISHED || !switch_to_reloaded_script(engine, ep, retcode)) break;
	}
	#ifndef NVGT_STUB
	debug_adapter_main_end();
	#endif
	g_script_can_reload = false;
	mod = engine->GetModule("nvgt_game", asGM_ONLY_IF_EXISTS); // Not the same as before if the script was reloaded.
	asIScriptFunction *outfunc = mod->GetFunctionByDecl("void on_exit()");
	g_exit_pending = g_threads_end_program = false;
	if (outfunc) {
		ctx = g_ctx_mgr->AddContext(engine, outfunc);
		if (ctx) {
			ctx->Execute();
			g_ctx_mgr->DoneWithContext(ctx);
		}
	}
	return end_script(engine, mod, retcode);
}

#ifndef NVGT_STUB
int PragmaCallback(const string &pragmaText, CScriptBuilder &builder, void* reloading) {
	asIScriptEngine *engine = builder.GetEngine();
	LayeredConfiguration &config = Application::instance().config();
	uint32_t pos = 0;
	uint32_t length = 0;
	string cleanText;
	asETokenClass prevClass = asTC_WHITESPACE;
	bool prev_quoted = false;
	// File names needn't be quoted, so the text is kept as it was written other than for comments, quotes and repeated spaces.
	while (pos < pragmaText.size()) {
		asETokenClass tokenClass = engine->ParseToken(pragmaText.c_str() + pos, 0, &length);
		string token = pragmaText.substr(pos, length);
		pos += length;
		if (tokenClass == asTC_COMMENT && (prevClass == asTC_WHITESPACE || prev_quoted)) tokenClass = asTC_WHITESPACE; // Otherwise it's part of a path such as sounds/*.
		if (tokenClass != asTC_WHITESPACE) {
			bool quoted = tokenClass == asTC_VALUE && token.starts_with("\"");
			if (quoted) {
				token.erase(0, 1);
				if (token.ends_with("\"")) token.pop_back();
			}
			if (!cleanText.empty() && (prevClass == asTC_WHITESPACE || quoted && prevClass == asTC_IDENTIFIER)) cleanText += " ";
			cleanText += token;
			prev_quoted = quoted;
		}
		prevClass = tokenClass;
	}
	if (reloading && !cleanText.starts_with("plugin ")) {
		// Anything else is in effect since the start of the program, or only matters when it is compiled.
		if (cleanText.starts_with("include ")) {
			string directory = Path(cleanText.substr(8)).makeAbsolute(Path(g_main_script_cwd)).toString();
			if (find(g_include_dirs.begin(), g_include_dirs.end(), directory) == g_include_dirs.end()) g_include_dirs.insert(g_include_dirs.begin(), directory);
		}
		return 0;
	}
	if (cleanText.starts_with("include ")) {
		cleanText.erase(0, 8);
		g_include_dirs.insert(g_include_dirs.begin(), cleanText);
	} else if (cleanText.starts_with("stub ")) g_stub = cleanText.substr(5);
	else if (cleanText.starts_with("embed ")) embed_pack(cleanText.substr(6), Path(cleanText.substr(6)).getFileName());
	else if (cleanText.starts_with("asset $")) add_game_asset_to_bundle(cleanText.substr(7), GAME_ASSET_UNCOMPRESSED);
	else if (cleanText.starts_with("asset")) add_game_asset_to_bundle(cleanText.substr(6));
	else if (cleanText.starts_with("document")) add_game_asset_to_bundle(cleanText.substr(9), GAME_ASSET_DOCUMENT);
	else if (cleanText.starts_with("plugin ")) {
		string plugin_name = cleanText.substr(7);
		if (find(g_pending_plugins.begin(), g_pending_plugins.end(), plugin_name) == g_pending_plugins.end())
			g_pending_plugins.push_back(plugin_name);
		builder.DefineWord(Poco::format("plugin_%s", plugin_name).c_str());
	} else if (cleanText.starts_with("compiled_basename ")) {
		string bn = cleanText.substr(18);
		if (bn == "*") config.remove("build.output_basename");
		else config.setString("build.output_basename", bn);
	} else if (cleanText.starts_with("bytecode_compression ")) {
		g_bc_compression_level = strtol(cleanText.substr(21).c_str(), NULL, 10);
		if (g_bc_compression_level < 0 || g_bc_compression_level > 9)
			return -1;
	} else if (cleanText.starts_with("config ")) {
		int sep = cleanText.find("=");
		string key, value;
		if (sep == string::npos) key = trim(cleanText.substr(7));
		else {
			key = trim(cleanText.substr(7, sep - 7));
			value = trim(cleanText.substr(sep + 1));
		}
		config.setString(key, value);
	} else if (cleanText.starts_with("namespace")) {
		string ns = cleanText.substr(10);
		int space = ns.rfind(" ");
		if (space == string::npos) return -1;
		g_system_namespaces[ns.substr(0, space)] = ns.substr(space + 1);
	} else if (cleanText == "console") config.setString("build.windows_console", "");
	else if (cleanText == "no_auto_chdir") config.setString("app.no_auto_chdir", "");
	else return -1;
	return 0;
}
int script_reload(CScriptArray* errors) {
	asIScriptEngine* engine = g_script_engine;
	auto fail = [&](const string& reason, int code = LAST_ERROR_INVALID_STATE) {
		set_last_error(code, "the script can't be reloaded: " + (reason.empty() ? "it can't be compiled" : reason));
		string text = "ERROR: " + reason;
		if (errors) {
			if (!reason.empty()) errors->InsertLast(&text);
			errors->Release();
		}
		return int(asERROR);
	};
	#ifdef NVGT_MOBILE
	return fail("reloading isn't supported on this platform", LAST_ERROR_NOT_SUPPORTED);
	#else
	if (!thread_is_main() || !g_script_can_reload || g_shutting_down) return fail("the script can only be reloaded by its main thread, after it has started and before it ends");
	if (g_dbg) return fail("the script can't be reloaded while it is being debugged");
	if (!pause_script_threads(100)) return fail("the script can't be reloaded while it runs threads");
	resume_script_threads();
	if (asIScriptModule* previous = engine->GetModule(g_reloading_module_name, asGM_ONLY_IF_EXISTS)) previous->Discard();
	g_script_reload_pending = false;
	script_message_scope messages(script_message_callback, errors);
	string reason;
	int result = asERROR;
	asIScriptModule* mod = nullptr;
	try {
		CScriptBuilder builder;
		builder.SetIncludeCallback(IncludeCallback, 0);
		builder.SetPragmaCallback(PragmaCallback, &g_script_reload_pending); // Anything that isn't null.
		result = builder.StartNewModule(engine, g_reloading_module_name);
		if (result >= 0) {
			mod = builder.GetModule();
			mod->SetAccessMask(NVGT_SUBSYSTEM_EVERYTHING);
			define_platform_words(builder);
			result = builder.AddSectionFromFile(g_main_script_file.c_str());
		}
		for (size_t i = 0; i < g_include_scripts.size() && result >= 0; i++) result = builder.AddSectionFromFile(g_include_scripts[i].c_str());
		vector<string> plugins;
		list_loaded_nvgt_plugins(plugins);
		for (const string& i : g_pending_plugins) {
			if (find(plugins.begin(), plugins.end(), i) != plugins.end()) continue;
			reason = "the plugin " + i + " can only be loaded when the script starts";
			result = asERROR;
		}
		if (result >= 0) result = builder.BuildModule();
		nvgt_entry_points ep;
		if (result >= 0 && (!resolve_entry_points(mod, ep, reason) || ep.use_callbacks != g_app_callback_mode)) {
			if (reason.empty()) reason = "the script can't change between main() and app_iterate() while it runs";
			result = asERROR;
		}
		if (result >= 0) {
			asIScriptContext* ctx = engine->RequestContext();
			result = ctx ? mod->ResetGlobalVars(ctx) : asERROR;
			end_nested_call(ctx, true);
		}
	} catch (Exception& e) {
		reason = exception_text(e);
		result = asERROR;
	} catch (exception& e) {
		reason = e.what();
		result = asERROR;
	}
	g_pending_plugins.clear();
	messages.end();
	if (result < 0) {
		if (mod) mod->Discard();
		return fail(reason, LAST_ERROR_INVALID_DATA);
	}
	g_script_reload_pending = true;
	if (errors) errors->Release();
	return asSUCCESS;
	#endif
}
// angelscript debugger stuff taken from asrun sample.
std::string StringToString(void* obj, int /* expandMembers */, CDebugger* /* dbg */) {
	std::string *val = reinterpret_cast<std::string*>(obj);
	std::stringstream s;
	s << "(len=" << val->length() << ") \"";
	if (val->length() < 240)
		s << *val << "\"";
	else
		s << val->substr(0, 240) << "...";
	return s.str();
}
std::string ArrayToString(void* obj, int expandMembers, CDebugger *dbg) {
	CScriptArray *arr = reinterpret_cast<CScriptArray*>(obj);
	std::stringstream s;
	s << "(len=" << arr->GetSize() << ")";
	if (expandMembers > 0) {
		s << " [";
		for (uint32_t n = 0; n < arr->GetSize(); n++) {
			s << dbg->ToString(arr->At(n), arr->GetElementTypeId(), expandMembers - 1, arr->GetArrayObjectType()->GetEngine());
			if (n < arr->GetSize() - 1)
				s << ", ";
		}
		s << "]";
	}
	return s.str();
}
std::string DictionaryToString(void* obj, int expandMembers, CDebugger *dbg) {
	CScriptDictionary *dic = reinterpret_cast<CScriptDictionary*>(obj);
	std::stringstream s;
	s << "(len=" << dic->GetSize() << ")";
	if (expandMembers > 0) {
		s << " [";
		uint32_t n = 0;
		for (CScriptDictionary::CIterator it = dic->begin(); it != dic->end(); it++, n++) {
			s << "[" << it.GetKey() << "] = ";
			const void* val = it.GetAddressOfValue();
			int typeId = it.GetTypeId();
			asIScriptContext *ctx = asGetActiveContext();
			s << dbg->ToString(const_cast<void*>(val), typeId, expandMembers - 1, ctx ? ctx->GetEngine() : 0);
			if (n < dic->GetSize() - 1)
				s << ", ";
		}
		s << "]";
	}
	return s.str();
}
std::string DateTimeToString(void* obj, int expandMembers, CDebugger *dbg) {
	Poco::DateTime *dt = reinterpret_cast<Poco::DateTime*>(obj);
	std::stringstream s;
	s << "{" << dt->year() << "-" << dt->month() << "-" << dt->day() << " ";
	s << dt->hour() << ":" << dt->minute() << ":" << dt->second() << "}";
	return s.str();
}
std::string Vector3ToString(void* obj, int expandMembers, CDebugger *dbg) {
	vector3 *v = reinterpret_cast<vector3*>(obj);
	return "vector(" + std::to_string(v->GetX()) + ", " + std::to_string(v->GetY()) + ", " + std::to_string(v->GetZ()) + ")";
}
#ifdef _WIN32
BOOL WINAPI debugger_ctrlc(DWORD event) {
	if ((event != CTRL_C_EVENT && event != CTRL_BREAK_EVENT) || !g_dbg || g_dbg->IsTakingCommands())
		return FALSE;
	g_as_debug_break = true;
	return TRUE;
}
#endif
void InitializeDebugger(asIScriptEngine *engine) {
	if (debug_adapter_active()) g_dbg = debug_adapter_create_debugger(engine);
	else {
		#ifdef _WIN32
		SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
		SetConsoleCtrlHandler(debugger_ctrlc, TRUE);
		#endif
		g_dbg = new CDebugger();
		g_dbg->SetEngine(engine);
	}
	g_dbg->RegisterToStringCallback(engine->GetTypeInfoByName("string"), StringToString);
	g_dbg->RegisterToStringCallback(engine->GetTypeInfoByName("array"), ArrayToString);
	g_dbg->RegisterToStringCallback(engine->GetTypeInfoByName("dictionary"), DictionaryToString);
	g_dbg->RegisterToStringCallback(engine->GetTypeInfoByName("datetime"), DateTimeToString);
	g_dbg->RegisterToStringCallback(engine->GetTypeInfoByName("vector"), Vector3ToString);
}
void asDebugBreak() {
	if (!g_dbg)
		return;
	if (!debug_adapter_active()) cout << "script debug break" << endl;
	g_dbg->TakeCommands(asGetActiveContext());
}
void asDebuggerAddFileBreakpoint(const std::string &file, int line) {
	if (g_dbg)
		g_dbg->AddFileBreakPoint(file, line);
}
void asDebuggerAddFuncBreakpoint(const std::string &func) {
	if (g_dbg)
		g_dbg->AddFuncBreakPoint(func);
}
#else
int script_reload(CScriptArray* errors) {
	string reason = "ERROR: a compiled script can't be reloaded";
	if (errors) {
		errors->InsertLast(&reason);
		errors->Release();
	}
	return asNOT_SUPPORTED;
}
void asDebugBreak() {} // Debugger not present for compiled executables.
void asDebuggerAddFileBreakpoint(const std::string &file, int line) {}
void asDebuggerAddFuncBreakpoint(const std::string &func) {}
#endif

asIScriptContext* RequestContextCallback(asIScriptEngine *engine, void* /*param*/) {
	asIScriptContext *ctx = 0;
	int pool_size = 0;
	{
		ScopedLock<Mutex> l(g_ctx_pool_mutex);
		pool_size = g_ctx_pool.size();
		if (pool_size) {
			ctx = g_ctx_pool.back();
			g_ctx_pool.pop_back();
		}
	}
	if (!pool_size) {
		ctx = engine->CreateContext();
		ctx->SetExceptionCallback(asFUNCTION(ExceptionHandlerCallback), NULL, asCALL_CDECL);
		ctx->SetLineCallback(asFUNCTION(nvgt_line_callback), NULL, asCALL_CDECL);
	}
	return ctx;
}
void ReturnContextCallback(asIScriptEngine *engine, asIScriptContext *ctx, void* /*param*/) {
	ctx->Unprepare();
	#ifdef NVGT_LIBRARY
	library_context_returned(ctx);
	#endif
	ctx->SetUserData(nullptr, CONTEXT_MGR); // Or yield() would act on the context manager wherever this context is reused, such as in an async call.
	ScopedLock<Mutex> l(g_ctx_pool_mutex);
	g_ctx_pool.push_back(ctx);
}
void ExceptionHandlerCallback(asIScriptContext *ctx, void* obj) {
	g_last_exception_callstack = get_call_stack();
	#ifndef NVGT_STUB
	debug_adapter_exception(ctx);
	#endif
}

#ifdef NVGT_LIBRARY
int library_execute(asIScriptContext* ctx) {
	const bool is_main = thread_is_main();
	if (is_main) g_ctx_mgr->AttachContext(ctx); // So that create_coroutine() and yield() work, library_run_coroutines() continues them.
	g_library_call_depth++;
	int r;
	do r = is_main ? ctx->Execute() : script_thread_execute(ctx);
	while (r == asEXECUTION_SUSPENDED);
	g_library_call_depth--;
	return r;
}
int library_call_depth() { return g_library_call_depth; }
bool library_exit_pending() { return thread_is_main() ? g_exit_pending.load() : g_library_thread_exit; }
int library_take_exit() {
	if (!thread_is_main()) {
		g_library_thread_exit = false;
		return g_library_thread_exit_code;
	}
	g_exit_pending = g_shutting_down = false;
	return g_retcode;
}
bool library_run(asIScriptFunction* func, bool& exited, int& retcode) {
	g_thread_exception_claimed = g_thread_exception_pending = false;
	asIScriptContext* ctx = g_ctx_mgr->AddContext(g_script_engine, func, true);
	if (!ctx) return false;
	g_threads_end_program = true;
	g_library_call_depth++;
	while (g_ctx_mgr->ExecuteScripts())
		;
	if (g_thread_exception_pending) end_after_thread_exception(); // As in ExecuteScript.
	g_library_call_depth--;
	g_threads_end_program = false;
	exited = g_exit_pending;
	if (exited) retcode = library_take_exit();
	else retcode = ctx->GetState() == asEXECUTION_FINISHED && func->GetReturnTypeId() == asTYPEID_INT32 ? int(ctx->GetReturnDWord()) : 0;
	g_ctx_mgr->DoneWithContext(ctx);
	return true;
}
int library_run_coroutines() {
	g_library_call_depth++;
	const int count = g_ctx_mgr->ExecuteScripts();
	g_library_call_depth--;
	return count;
}
static nvgt_sdl_callback_state* g_library_app = nullptr; // Set from library_app_start() until app_quit() has returned.
bool library_uses_callbacks(asIScriptModule* mod) {
	nvgt_entry_points ep;
	string err;
	return resolve_entry_points(mod, ep, err) && ep.use_callbacks;
}
bool library_app_has_iterate(asIScriptModule* mod) { return mod->GetFunctionByDecl("app_result app_iterate()") || mod->GetFunctionByDecl("bool app_iterate()"); }
static bool library_app_continue(SDL_AppResult result, int& retcode) {
	if (result == SDL_APP_CONTINUE) return true;
	g_threads_end_program = false;
	g_exit_pending = g_shutting_down = false;
	nvgt_sdl_app_quit(g_library_app, result);
	g_ctx_mgr->AbortAll(); // As in ExecuteScript.
	g_exit_pending = g_shutting_down = false; // app_quit() can also call exit().
	retcode = g_library_app->retcode != 0 ? g_library_app->retcode : result == SDL_APP_FAILURE ? 1 : 0;
	library_app_abandon();
	return false;
}
bool library_app_start(asIScriptModule* mod, int& retcode) {
	g_thread_exception_claimed = g_thread_exception_pending = false;
	g_library_app = new nvgt_sdl_callback_state;
	g_library_app->engine = g_script_engine;
	string err;
	resolve_entry_points(mod, g_library_app->ep, err); // This finds all functions even if it would prefer main().
	g_app_callback_mode = g_threads_end_program = true;
	g_library_call_depth++;
	void* appstate = nullptr;
	g_active_callback_state = g_library_app;
	const bool running = library_app_continue(nvgt_sdl_app_init(&appstate, 0, nullptr), retcode);
	g_active_callback_state = nullptr;
	g_library_call_depth--;
	return running;
}
bool library_app_iterate(int& retcode, bool fail) {
	g_library_call_depth++;
	SDL_AppResult result = fail ? SDL_APP_FAILURE : SDL_APP_CONTINUE;
	if (fail) g_library_app->retcode = -1;
	SDL_Event event;
	while (result == SDL_APP_CONTINUE && SDL_PollEvent(&event)) result = nvgt_sdl_app_event(g_library_app, &event);
	if (result == SDL_APP_CONTINUE) result = nvgt_sdl_app_iterate(g_library_app);
	const bool running = library_app_continue(result, retcode);
	g_library_call_depth--;
	return running;
}
void library_app_pace(uint64_t frame_start) {
	const char* hint = SDL_GetHint(SDL_HINT_MAIN_CALLBACK_RATE);
	if (!hint) return;
	if (!SDL_strcmp(hint, "waitevent")) {
		SDL_WaitEvent(nullptr);
		return;
	}
	const double rate = SDL_atof(hint);
	const uint64_t frame = rate > 0 ? uint64_t(SDL_NS_PER_SECOND / rate) : 0, elapsed = SDL_GetTicksNS() - frame_start;
	if (elapsed < frame) SDL_DelayNS(frame - elapsed);
}
void library_app_stop(int& retcode) {
	g_library_call_depth++;
	library_app_continue(SDL_APP_SUCCESS, retcode);
	g_library_call_depth--;
}
void library_app_abandon() {
	delete g_library_app;
	g_library_app = nullptr;
	g_threads_end_program = false;
}
// Including files and the directives reach beyond the script itself, which permissions know nothing of. refused is a bool.
static int library_refuse_include(const char* file_name, const char* section_name, CScriptBuilder* builder, void* refused) {
	*(bool*)refused = true;
	builder->GetEngine()->WriteMessage(section_name, 0, 0, asMSGTYPE_ERROR, format("a script with permissions can't include %s", string(file_name)).c_str());
	return -1;
}
static int library_refuse_pragma(const string& text, CScriptBuilder& builder, void* refused) {
	*(bool*)refused = true;
	builder.GetEngine()->WriteMessage("", 0, 0, asMSGTYPE_ERROR, "a script with permissions can't use #pragma");
	return -1;
}
static int library_pragma_callback(const string& text, CScriptBuilder& builder, void* user) {
	if (text.find("namespace") == text.find_first_not_of(" \t") && text.find("namespace") != string::npos) return -1; // The engine is configured already.
	return PragmaCallback(text, builder, nullptr);
}
asIScriptModule* library_build(const string& module_name, const string& section_name, const string* code, const vector<string>* permissions, bool& refused) {
	refused = false;
	asIScriptEngine* engine = g_script_engine;
	g_pending_plugins.clear();
	if (g_platform == "auto") determine_compile_platform();
	CScriptBuilder builder;
	builder.SetIncludeCallback(permissions ? library_refuse_include : IncludeCallback, &refused);
	builder.SetPragmaCallback(permissions ? library_refuse_pragma : library_pragma_callback, &refused);
	if (builder.StartNewModule(engine, module_name.c_str()) < 0) return nullptr;
	asIScriptModule* mod = builder.GetModule();
	mod->SetAccessMask(NVGT_SUBSYSTEM_EVERYTHING);
	try {
		if (permissions) script_permissions_set(mod, *permissions);
		define_platform_words(builder);
		bool success = (code ? builder.AddSectionFromMemory(section_name.c_str(), code->c_str(), code->size()) : builder.AddSectionFromFile(section_name.c_str())) >= 0;
		ConfigureEngineOptions(engine); // The script may have set some with #pragma config.
		for (size_t i = 0; i < g_pending_plugins.size() && success; i++) {
			string error = "failed to load plugin";
			success = load_nvgt_plugin(g_pending_plugins[i], &error);
			if (!success) engine->WriteMessage(section_name.c_str(), 0, 0, asMSGTYPE_ERROR, error.c_str());
		}
		if (success && builder.BuildModule() >= 0) {
			if (script_permissions_check(mod)) return mod;
			refused = true;
		}
	} catch (exception& e) {
		engine->WriteMessage(section_name.c_str(), 0, 0, asMSGTYPE_ERROR, describe_exception(e).text.c_str());
	}
	mod->Discard();
	return nullptr;
}
void library_begin() {
	thread_set_main();
	resume_script_threads();
	g_initialising_globals = false;
	if (g_ctx_mgr) return; // ConfigureEngine has just created it.
	g_ctx_mgr = new CContextMgr();
	g_ctx_mgr->SetGetTimeCallback(GetTimeCallback);
	g_ctx_mgr->SetExceptionCallback(uncaught_exception_callback);
}
void library_end_coroutines() {
	g_ctx_mgr->AbortAll();
	delete g_ctx_mgr;
	g_ctx_mgr = nullptr;
}
void library_release_contexts() {
	ScopedLock<Mutex> l(g_ctx_pool_mutex);
	for (asIScriptContext* ctx : g_ctx_pool) ctx->Release();
	g_ctx_pool.clear();
}
#endif

asITypeInfo* get_array_type(const std::string &decl) {
	static Mutex cache_mutex; // Many functions that return arrays can be called from any thread.
	ScopedLock<Mutex> l(cache_mutex);
	if (auto it = g_type_info_cache.find(decl); it != g_type_info_cache.end()) return it->second;
	asITypeInfo *t = g_script_engine->GetTypeInfoByDecl(decl.c_str());
	if (t) g_type_info_cache[decl] = t;
	return t;
}
// As of Angelscript 2.38.0, we need a custom dictionary method to retrieve strings because our string class has constructors for int and double, causing dictionary::get(string, ?&out) to throw a multiple defined signature error.
bool script_dictionary_get_string(CScriptDictionary* dict, const std::string& key, std::string* value) {
	return dict->Get(key, value, g_script_engine->GetStringFactory());
}

// Try not to register things here unless absolutely no other place can be found for them.
void RegisterUnsorted(asIScriptEngine *engine) {
	engine->SetDefaultAccessMask(NVGT_SUBSYSTEM_GENERAL);
	engine->RegisterGlobalProperty("const string NVGT_VERSION", (void*)&NVGT_VERSION);
	engine->RegisterGlobalProperty("const string NVGT_VERSION_COMMIT_HASH", (void*)&NVGT_VERSION_COMMIT_HASH);
	engine->RegisterGlobalProperty("const string NVGT_VERSION_BUILD_TIME", (void*)&NVGT_VERSION_BUILD_TIME);
	engine->RegisterGlobalProperty("const uint NVGT_VERSION_BUILD_TIMESTAMP", (void*)&NVGT_VERSION_BUILD_TIMESTAMP);
	engine->RegisterGlobalProperty("const int NVGT_VERSION_MAJOR", (void*)&NVGT_VERSION_MAJOR);
	engine->RegisterGlobalProperty("const int NVGT_VERSION_MINOR", (void*)&NVGT_VERSION_MINOR);
	engine->RegisterGlobalProperty("const int NVGT_VERSION_PATCH", (void*)&NVGT_VERSION_PATCH);
	engine->RegisterGlobalProperty("const string NVGT_VERSION_TYPE", (void*)&NVGT_VERSION_TYPE);
	engine->RegisterGlobalFunction("void debug_break()", asFUNCTION(asDebugBreak), asCALL_CDECL);
	engine->RegisterGlobalFunction("void debug_add_file_breakpoint(const string&in filename, int line)", asFUNCTION(asDebuggerAddFileBreakpoint), asCALL_CDECL);
	engine->RegisterGlobalFunction("void debug_add_func_breakpoint(const string&in function_name)", asFUNCTION(asDebuggerAddFuncBreakpoint), asCALL_CDECL);
	engine->RegisterGlobalProperty("const string[]@ ARGS", &g_command_line_args);
	engine->RegisterGlobalProperty("const timestamp SCRIPT_BUILD_TIME", &g_script_build_time);
	engine->RegisterGlobalProperty("const uint SCRIPT_RELOAD_COUNT", &g_script_reload_count);
	//engine->RegisterObjectMethod("dictionary", "bool get(const string&in key, string&out value) const", asFUNCTION(script_dictionary_get_string), asCALL_CDECL_OBJFIRST);
}
