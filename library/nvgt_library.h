/* nvgt_library.h - the C interface of nvgt.dll, libnvgt.so and libnvgt.dylib, with which programs written in other languages use NVGT
 * The page "Using NVGT from Other Languages" of the documentation explains it, and there are examples in C and Python in library/example.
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

#ifndef NVGT_LIBRARY_H
#define NVGT_LIBRARY_H

#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
	#define NVGT_CALL __cdecl
	#ifdef NVGT_LIBRARY
		#define NVGT_API __declspec(dllexport)
	#else
		#define NVGT_API __declspec(dllimport)
	#endif
#else
	#define NVGT_CALL
	#define NVGT_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* The version of this interface, the major number in the upper 16 bits and the minor one in the lower 16. Functions, types of values and members at the end of structures that begin with struct_size can be added in a minor version. Anything else needs a new major version. */
#define NVGT_LIBRARY_API_VERSION 0x00010002

/* Handles. They aren't pointers to anything that a program can read, and a handle that was already released is recognized and refused with NVGT_ERROR_INVALID_HANDLE. */
typedef struct nvgt_engine nvgt_engine;
typedef struct nvgt_script nvgt_script;
typedef struct nvgt_object nvgt_object;

/* What functions return. The values below 1000 and NVGT_ERROR_CANCELED are those of get_last_error() in scripts. */
typedef int32_t nvgt_result;
enum {
	NVGT_ERROR_CANCELED = -12,
	NVGT_OK = 0,
	NVGT_ERROR_UNKNOWN = 1,
	NVGT_ERROR_INVALID_ARGUMENT = 2,
	NVGT_ERROR_INVALID_STATE = 3,
	NVGT_ERROR_NOT_SUPPORTED = 4,
	NVGT_ERROR_OUT_OF_MEMORY = 5,
	NVGT_ERROR_NOT_FOUND = 6,
	NVGT_ERROR_ALREADY_EXISTS = 7,
	NVGT_ERROR_ACCESS_DENIED = 8,
	NVGT_ERROR_IN_USE = 9,
	NVGT_ERROR_NOT_EMPTY = 10,
	NVGT_ERROR_INVALID_PATH = 11,
	NVGT_ERROR_DISK_FULL = 12,
	NVGT_ERROR_READ = 13,
	NVGT_ERROR_WRITE = 14,
	NVGT_ERROR_INVALID_DATA = 15,
	NVGT_ERROR_DECRYPTION = 16,
	NVGT_ERROR_TIMEOUT = 17,
	NVGT_ERROR_HOST_NOT_FOUND = 18,
	NVGT_ERROR_CONNECTION_FAILED = 19,
	NVGT_ERROR_CONNECTION_LOST = 20,
	NVGT_ERROR_TLS = 21,
	NVGT_ERROR_NETWORK = 22,
	NVGT_ERROR_AUDIO_DEVICE = 23,
	NVGT_ERROR_INVALID_HANDLE = 1000,
	NVGT_ERROR_COMPILATION = 1001, /* The text holds the messages of the compiler. */
	NVGT_ERROR_EXCEPTION = 1002, /* A script threw an exception that it didn't catch. The text tells where. */
	NVGT_ERROR_EXITED = 1003 /* The script called exit(). nvgt_get_exit_code() returns the code. */
};

/* A value that is passed to or received from a script. This structure never changes its size. */
enum {
	NVGT_TYPE_NULL = 0, /* No value, or a null handle. */
	NVGT_TYPE_BOOL = 1, /* as.boolean, 0 or 1. */
	NVGT_TYPE_INT = 2, /* as.integer, for all signed integers and enums. */
	NVGT_TYPE_UINT = 3, /* as.uinteger, for all unsigned integers. */
	NVGT_TYPE_FLOAT = 4, /* as.number, for float and double. */
	NVGT_TYPE_STRING = 5, /* as.string and length. UTF-8 text, or any bytes. */
	NVGT_TYPE_OBJECT = 6 /* as.object, any other type of a script. */
};
#define NVGT_VALUE_OWNED 1 /* The string or object belongs to the value, so nvgt_value_clear() releases it. Only the library sets this. */
typedef struct nvgt_value {
	uint32_t type;
	uint32_t flags; /* 0 or NVGT_VALUE_OWNED. */
	uint64_t length; /* The length of a string in bytes, otherwise 0. */
	union {
		uint64_t boolean;
		int64_t integer;
		uint64_t uinteger;
		double number;
		const char* string;
		nvgt_object* object;
	} as;
} nvgt_value;

enum {
	NVGT_LOG_ERROR = 1, /* An exception that couldn't be returned by any function, such as one in a coroutine or a thread of the script. */
	NVGT_LOG_WARNING = 2 /* A warning of the compiler. */
};
/* Can be called on any thread, but never on 2 at once. The text is only valid until the callback returns. The callback must not call the library. */
typedef void (NVGT_CALL* nvgt_log_callback)(void* user_data, int32_t level, const char* text);

/* A function that scripts can call. Store what it returns in result, which is of type NVGT_TYPE_NULL at first. A string there must stay valid until the function has returned, or be stored with nvgt_value_set_string(). The arguments belong to the library and are released afterwards, use nvgt_value_copy() to keep one. For parameters that are declared as &out or &inout, store the new value in the argument, after nvgt_value_clear() if it's &inout. An argument for a parameter of any type (?&in or ?&out) is converted from or to the type that the script uses, which nvgt_get_argument_type() returns.
 * If the function is declared to return a reference such as int&, the result must be the handle of a variable from nvgt_variable_create().
 * Return NVGT_OK, or anything else to throw an exception in the script, whose text can be set with nvgt_set_error(). */
typedef nvgt_result (NVGT_CALL* nvgt_function_callback)(void* user_data, nvgt_value* arguments, size_t argument_count, nvgt_value* result);

typedef struct nvgt_options {
	uint32_t struct_size; /* sizeof(nvgt_options). */
	uint32_t flags; /* Must be 0. */
	nvgt_log_callback log_callback; /* Can be NULL. */
	void* log_user_data;
} nvgt_options;

/* Versions. These 2 functions can be called at any time. */
NVGT_API uint32_t NVGT_CALL nvgt_get_api_version(void); /* The NVGT_LIBRARY_API_VERSION that the library was built with. */
NVGT_API const char* NVGT_CALL nvgt_get_version(void); /* The version of NVGT. The string is valid forever. */

/* The reason why the last function of the library that failed on this thread did so. A function that succeeds doesn't change it. The text is valid until another one fails on the same thread. */
NVGT_API nvgt_result NVGT_CALL nvgt_get_last_error(void);
NVGT_API const char* NVGT_CALL nvgt_get_last_error_text(void);
NVGT_API int32_t NVGT_CALL nvgt_get_exit_code(void); /* The one that a script gave to exit() when a call on this thread last returned NVGT_ERROR_EXITED. */
NVGT_API void NVGT_CALL nvgt_set_error(nvgt_result code, const char* text); /* For a callback that is about to return this code. */

/* The engine. Only one can exist at a time in a process. The thread that creates it is the main thread until it's destroyed. Options can be NULL. */
NVGT_API nvgt_result NVGT_CALL nvgt_engine_create(const nvgt_options* options, nvgt_engine** engine); /* Main thread. */
NVGT_API nvgt_result NVGT_CALL nvgt_engine_destroy(nvgt_engine* engine); /* Main thread. Releases all scripts and objects, whose handles become invalid. */
NVGT_API nvgt_result NVGT_CALL nvgt_engine_update(nvgt_engine* engine, int32_t* coroutine_count); /* Main thread. Continues coroutines and collects garbage. The count can be NULL. */
NVGT_API nvgt_result NVGT_CALL nvgt_engine_set_option(nvgt_engine* engine, const char* name, const char* value); /* Main thread. The same as #pragma config, for scripts that are loaded afterwards. */
NVGT_API nvgt_result NVGT_CALL nvgt_engine_add_include_directory(nvgt_engine* engine, const char* path); /* Main thread. The folder "include" next to the library is always searched. */
NVGT_API nvgt_result NVGT_CALL nvgt_engine_load_plugin(nvgt_engine* engine, const char* name); /* Main thread. The same as #pragma plugin. Plugins stay loaded until the process ends. */
NVGT_API nvgt_result NVGT_CALL nvgt_engine_register_function(nvgt_engine* engine, const char* declaration, nvgt_function_callback callback, void* user_data); /* Main thread. For scripts that are loaded afterwards. */
NVGT_API nvgt_result NVGT_CALL nvgt_get_argument_type(size_t index, nvgt_value* type); /* Since version 1.1. Only for a callback that is being called: the type of an argument, counted from 0, such as "uint8" or "string". This tells what the script expects from a parameter that is declared as ?&out. It is "void" if the script passed null to ?&in, or doesn't want the value of ?&out. */
NVGT_API nvgt_result NVGT_CALL nvgt_get_calling_script(nvgt_script** script); /* Since version 1.2. Only for a callback that is being called: the script whose code has called it, so that it can treat scripts differently. This is the handle from the function that has loaded the script, don't release it for this. While the global variables of a script are initialized, that function hasn't returned yet, but has already stored the handle. Fails with NVGT_ERROR_NOT_FOUND if no script did so directly, for example because the program used nvgt_engine_call() or a script passed the function to async. Refuse what isn't for everyone in this case. */
NVGT_API nvgt_result NVGT_CALL nvgt_engine_set_script_permissions(nvgt_engine* engine, const char* const* rules, size_t count); /* Main thread. Since version 1.2. Limits what the scripts that are loaded afterwards can use, with the rules of script_module::set_permissions, such as "*", "-group:filesystem" or the name of a function of the program. NULL removes the limits, and a count of 0 with any other pointer allows nothing. A script that uses anything else, or #include or #pragma, isn't loaded, which fails with NVGT_ERROR_ACCESS_DENIED. Load plugins and register functions before you name them in a rule. This doesn't limit time or memory. */

/* Since version 1.1. Variables that belong to the program, for its functions that return a reference, through which scripts can read and change them. The type can be that of a number or a boolean, an enumeration, "string", a value type such as "vector", or a handle such as "sound@". The value can be NULL for the default one. Create a variable once and return it as often as needed: *result = nvgt_handle(variable). Release it with nvgt_object_release(), which doesn't harm a script that is still using it. Other functions of the library don't accept it. */
NVGT_API nvgt_result NVGT_CALL nvgt_variable_create(nvgt_engine* engine, const char* type, const nvgt_value* value, nvgt_object** variable);
NVGT_API nvgt_result NVGT_CALL nvgt_variable_get(nvgt_object* variable, nvgt_value* value);
NVGT_API nvgt_result NVGT_CALL nvgt_variable_set(nvgt_object* variable, const nvgt_value* value);

/* Values. A string that is passed with a length of SIZE_MAX ends at its first 0 byte. */
NVGT_API nvgt_result NVGT_CALL nvgt_value_set_string(nvgt_value* value, const char* string, size_t length); /* Stores a copy. Doesn't release a previous value. */
NVGT_API nvgt_result NVGT_CALL nvgt_value_copy(nvgt_value* destination, const nvgt_value* source); /* The copy of a string is a new one, that of an object refers to the same object. Doesn't release a previous value. */
NVGT_API void NVGT_CALL nvgt_value_clear(nvgt_value* value); /* Releases what belongs to the value, which then is of type NVGT_TYPE_NULL. */

/* Scripts. Several can be loaded at once. Loading one initializes its global variables but doesn't run main(). */
NVGT_API nvgt_result NVGT_CALL nvgt_script_load_file(nvgt_engine* engine, const char* path, nvgt_script** script); /* Main thread. */
NVGT_API nvgt_result NVGT_CALL nvgt_script_load_string(nvgt_engine* engine, const char* name, const char* code, size_t length, nvgt_script** script); /* Main thread. The name appears in messages, and relative includes are searched for in its folder. */
NVGT_API nvgt_result NVGT_CALL nvgt_script_release(nvgt_script* script); /* Main thread. Fails with NVGT_ERROR_IN_USE while the script is being called. */
NVGT_API nvgt_result NVGT_CALL nvgt_script_run(nvgt_script* script, const char* const* arguments, size_t argument_count, int32_t* exit_code); /* Main thread. Runs main() until it and all coroutines have ended, then on_exit(). Since version 1.1, a script with app_iterate() instead of main() is run until it ends. The arguments become ARGS. */
/* Since version 1.1. These run a script with app_iterate() from the loop of the program instead. All are for the main thread, and running and exit_code can be NULL. Once the script has ended, running is 0, app_quit() and on_exit() were called, exit_code is set, and nvgt_script_stop() isn't needed. This is also the case when NVGT_ERROR_EXCEPTION is returned. Only one script can run at a time. */
NVGT_API nvgt_result NVGT_CALL nvgt_script_start(nvgt_script* script, const char* const* arguments, size_t argument_count, int32_t* running, int32_t* exit_code); /* Calls app_init(). */
NVGT_API nvgt_result NVGT_CALL nvgt_script_iterate(nvgt_script* script, int32_t* running, int32_t* exit_code); /* Processes events and passes them to app_event(), continues coroutines, and calls app_iterate() once. Use this instead of nvgt_engine_update(). */
NVGT_API nvgt_result NVGT_CALL nvgt_script_stop(nvgt_script* script, int32_t* exit_code); /* Ends the script early. app_quit() receives APP_SUCCESS. */
NVGT_API nvgt_result NVGT_CALL nvgt_script_execute(nvgt_script* script, const char* code, const char* return_type, nvgt_value* result); /* Main thread. Compiles and executes statements. The type can be NULL if they return nothing. */

/* Calls. The function is a name if this and the arguments tell which one is meant, otherwise its declaration, such as "int add(int, int)". Either can begin with a namespace. Arguments with a default value can be left out at the end. For parameters that are declared as &out or &inout, the argument is replaced with the new value, which must be cleared. For ?&out, pass a value of the type that you want, such as nvgt_int(0). The result can be NULL, otherwise it must be cleared and is of type NVGT_TYPE_NULL if the call fails. */
NVGT_API nvgt_result NVGT_CALL nvgt_script_call(nvgt_script* script, const char* function, nvgt_value* arguments, size_t argument_count, nvgt_value* result);
NVGT_API nvgt_result NVGT_CALL nvgt_engine_call(nvgt_engine* engine, const char* function, nvgt_value* arguments, size_t argument_count, nvgt_value* result); /* Calls a function that is built into NVGT, such as "ticks". */
NVGT_API nvgt_result NVGT_CALL nvgt_script_get_global(nvgt_script* script, const char* name, nvgt_value* value);
NVGT_API nvgt_result NVGT_CALL nvgt_script_set_global(nvgt_script* script, const char* name, const nvgt_value* value);
NVGT_API nvgt_result NVGT_CALL nvgt_engine_get_global(nvgt_engine* engine, const char* name, nvgt_value* value); /* Variables and properties that are built into NVGT, such as "sound_master_volume". */
NVGT_API nvgt_result NVGT_CALL nvgt_engine_set_global(nvgt_engine* engine, const char* name, const nvgt_value* value);

/* Objects of any class. A script can be NULL for classes that are built into NVGT. */
NVGT_API nvgt_result NVGT_CALL nvgt_object_create(nvgt_engine* engine, nvgt_script* script, const char* type, nvgt_value* arguments, size_t argument_count, nvgt_object** object);
NVGT_API nvgt_result NVGT_CALL nvgt_object_release(nvgt_object* object); /* For objects from functions with an nvgt_object** parameter. Those in values are released with nvgt_value_clear(). */
NVGT_API nvgt_result NVGT_CALL nvgt_object_call(nvgt_object* object, const char* method, nvgt_value* arguments, size_t argument_count, nvgt_value* result);
NVGT_API nvgt_result NVGT_CALL nvgt_object_get(nvgt_object* object, const char* property, nvgt_value* value);
NVGT_API nvgt_result NVGT_CALL nvgt_object_set(nvgt_object* object, const char* property, const nvgt_value* value);
NVGT_API nvgt_result NVGT_CALL nvgt_object_get_type(nvgt_object* object, nvgt_value* name);

/* Audio. All of these work with objects of the classes audio_engine, mixer and sound, so anything else that scripts can do with them is available through the functions above, and sounds can be exchanged with scripts. Positions are given in the order x, y, z. The functions for mixers also accept sounds, as long as something is loaded into them. */
enum { /* The same as those that begin with AUDIO_ENGINE in scripts. */
	NVGT_AUDIO_DURATIONS_IN_FRAMES = 1,
	NVGT_AUDIO_NO_AUTO_START = 2,
	NVGT_AUDIO_NO_DEVICE = 4, /* Plays nothing by itself, the program fetches the output with nvgt_audio_read(). */
	NVGT_AUDIO_NO_CLIP = 8,
	NVGT_AUDIO_PERCENTAGE_ATTRIBUTES = 16 /* Volumes in decibels, pan and pitch in percent. The default engine uses this, others only if it's given. */
};
enum {
	NVGT_PCM_UINT8 = 1,
	NVGT_PCM_INT16 = 2,
	NVGT_PCM_INT32 = 4,
	NVGT_PCM_FLOAT32 = 5
};
NVGT_API nvgt_result NVGT_CALL nvgt_audio_create(nvgt_engine* engine, uint32_t flags, int32_t sample_rate, int32_t channels, nvgt_object** audio); /* 0 chooses the default rate or number of channels. */
NVGT_API nvgt_result NVGT_CALL nvgt_audio_set_default(nvgt_object* audio); /* Makes sounds of scripts use this audio engine from now on. If nothing has used the default one before, no audio device is opened for it. */
NVGT_API nvgt_result NVGT_CALL nvgt_audio_read(nvgt_object* audio, float* frames, uint64_t frame_count, uint64_t* frames_read); /* frames needs room for frame_count multiplied by the number of channels. frames_read can be NULL. */
NVGT_API nvgt_result NVGT_CALL nvgt_audio_set_listener(nvgt_object* audio, uint32_t index, const float* position, const float* direction, const float* world_up); /* 3 numbers each, or NULL to keep the current ones. */
NVGT_API nvgt_result NVGT_CALL nvgt_mixer_create(nvgt_engine* engine, nvgt_object* audio, nvgt_object** mixer); /* audio can be NULL for the default engine, here and in the next function. */
NVGT_API nvgt_result NVGT_CALL nvgt_sound_create(nvgt_engine* engine, nvgt_object* audio, nvgt_object** sound);
NVGT_API nvgt_result NVGT_CALL nvgt_sound_load(nvgt_object* sound, const char* path, nvgt_object* pack); /* pack can be NULL to load a file from the disk. */
NVGT_API nvgt_result NVGT_CALL nvgt_sound_stream(nvgt_object* sound, const char* path, nvgt_object* pack);
NVGT_API nvgt_result NVGT_CALL nvgt_sound_load_memory(nvgt_object* sound, const void* data, size_t size); /* The content of a file in any supported format. The data isn't needed afterwards. */
NVGT_API nvgt_result NVGT_CALL nvgt_sound_load_pcm(nvgt_object* sound, const void* samples, size_t size, int32_t format, int32_t sample_rate, int32_t channels); /* The size is in bytes. The samples aren't needed afterwards. */
NVGT_API nvgt_result NVGT_CALL nvgt_sound_play(nvgt_object* sound, int32_t looping);
NVGT_API nvgt_result NVGT_CALL nvgt_sound_pause(nvgt_object* sound);
NVGT_API nvgt_result NVGT_CALL nvgt_sound_stop(nvgt_object* sound);
NVGT_API nvgt_result NVGT_CALL nvgt_sound_seek(nvgt_object* sound, uint64_t milliseconds);
NVGT_API nvgt_result NVGT_CALL nvgt_sound_get_time(nvgt_object* sound, uint64_t* position, uint64_t* length); /* In milliseconds. Either can be NULL. */
NVGT_API nvgt_result NVGT_CALL nvgt_sound_get_playing(nvgt_object* sound, int32_t* playing);
NVGT_API nvgt_result NVGT_CALL nvgt_mixer_set_volume(nvgt_object* mixer, float volume); /* The units of this and the next 2 functions depend on NVGT_AUDIO_PERCENTAGE_ATTRIBUTES. */
NVGT_API nvgt_result NVGT_CALL nvgt_mixer_set_pan(nvgt_object* mixer, float pan);
NVGT_API nvgt_result NVGT_CALL nvgt_mixer_set_pitch(nvgt_object* mixer, float pitch);
NVGT_API nvgt_result NVGT_CALL nvgt_mixer_set_position(nvgt_object* mixer, float x, float y, float z); /* Also enables spatialization. */
NVGT_API nvgt_result NVGT_CALL nvgt_mixer_set_parent(nvgt_object* mixer, nvgt_object* parent); /* parent can be NULL, and must not be a sound. */

/* Speech through the screen reader that is running. For voices, create an object of the class tts_voice. */
NVGT_API nvgt_result NVGT_CALL nvgt_speech_speak(nvgt_engine* engine, const char* text, int32_t interrupt); /* Fails with NVGT_ERROR_NOT_FOUND if there is no screen reader. Also outputs braille. */
NVGT_API nvgt_result NVGT_CALL nvgt_speech_stop(nvgt_engine* engine);
NVGT_API nvgt_result NVGT_CALL nvgt_speech_get_screen_reader(nvgt_engine* engine, nvgt_value* name); /* An empty string if there is none. */

/* Packs. These are objects of the class pack_file. */
NVGT_API nvgt_result NVGT_CALL nvgt_pack_open(nvgt_engine* engine, const char* path, const char* key, nvgt_object** pack); /* key can be NULL, here and in the next function. */
NVGT_API nvgt_result NVGT_CALL nvgt_pack_create(nvgt_engine* engine, const char* path, const char* key, nvgt_object** pack); /* Replaces an existing file. The pack is complete after nvgt_pack_close(). */
NVGT_API nvgt_result NVGT_CALL nvgt_pack_add_file(nvgt_object* pack, const char* path, const char* name);
NVGT_API nvgt_result NVGT_CALL nvgt_pack_add_memory(nvgt_object* pack, const char* name, const void* data, size_t size);
NVGT_API nvgt_result NVGT_CALL nvgt_pack_read(nvgt_object* pack, const char* name, nvgt_value* data); /* A string with the content of the file. */
NVGT_API nvgt_result NVGT_CALL nvgt_pack_close(nvgt_object* pack);

#ifdef __cplusplus
}
#endif

/* Shorthands to fill arguments in C and C++. */
static inline nvgt_value nvgt_null(void) { nvgt_value v = {NVGT_TYPE_NULL, 0, 0, {0}}; return v; }
static inline nvgt_value nvgt_bool(int x) { nvgt_value v = nvgt_null(); v.type = NVGT_TYPE_BOOL; v.as.boolean = x ? 1 : 0; return v; }
static inline nvgt_value nvgt_int(int64_t x) { nvgt_value v = nvgt_null(); v.type = NVGT_TYPE_INT; v.as.integer = x; return v; }
static inline nvgt_value nvgt_uint(uint64_t x) { nvgt_value v = nvgt_null(); v.type = NVGT_TYPE_UINT; v.as.uinteger = x; return v; }
static inline nvgt_value nvgt_float(double x) { nvgt_value v = nvgt_null(); v.type = NVGT_TYPE_FLOAT; v.as.number = x; return v; }
static inline nvgt_value nvgt_bytes(const char* x, size_t length) { nvgt_value v = nvgt_null(); v.type = NVGT_TYPE_STRING; v.length = length; v.as.string = x; return v; } /* The string isn't copied. */
static inline nvgt_value nvgt_string(const char* x) { size_t length = 0; while (x[length]) length++; return nvgt_bytes(x, length); }
static inline nvgt_value nvgt_handle(nvgt_object* x) { nvgt_value v = nvgt_null(); v.type = NVGT_TYPE_OBJECT; v.as.object = x; return v; } /* The handle still belongs to the caller. */

#endif
