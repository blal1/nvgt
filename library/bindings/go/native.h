/* The functions of nvgt_library.h, which are looked up when the library is loaded. Go can't call pointers to functions, so each one has a wrapper that begins with go_. Handles are passed as numbers.
 * A function that a newer minor version adds needs a line here and a method that calls it. */
#ifndef NVGT_GO_NATIVE_H
#define NVGT_GO_NATIVE_H
#include <nvgt_library.h>

typedef uintptr_t handle;
typedef const char* text;
#define ENGINE (nvgt_engine*)e
#define SCRIPT (nvgt_script*)s
#define OBJECT (nvgt_object*)o

#define NVGT_FUNCTIONS(F) \
	F(uint32_t, get_api_version, (void), ()) \
	F(text, get_version, (void), ()) \
	F(text, get_last_error_text, (void), ()) \
	F(int32_t, get_exit_code, (void), ()) \
	F(nvgt_result, engine_destroy, (handle e), (ENGINE)) \
	F(nvgt_result, engine_update, (handle e, int32_t* count), (ENGINE, count)) \
	F(nvgt_result, engine_set_option, (handle e, text name, text value), (ENGINE, name, value)) \
	F(nvgt_result, engine_add_include_directory, (handle e, text path), (ENGINE, path)) \
	F(nvgt_result, engine_load_plugin, (handle e, text name), (ENGINE, name)) \
	F(nvgt_result, get_argument_type, (size_t index, nvgt_value* type), (index, type)) \
	F(nvgt_result, get_calling_script, (handle* s), ((nvgt_script**)s)) \
	F(nvgt_result, engine_set_script_permissions, (handle e, char** rules, size_t count), (ENGINE, (const char* const*)rules, count)) \
	F(nvgt_result, variable_create, (handle e, text type, nvgt_value* value, handle* o), (ENGINE, type, value, (nvgt_object**)o)) \
	F(nvgt_result, variable_get, (handle o, nvgt_value* value), (OBJECT, value)) \
	F(nvgt_result, variable_set, (handle o, nvgt_value* value), (OBJECT, value)) \
	F(nvgt_result, value_copy, (nvgt_value* destination, nvgt_value* source), (destination, source)) \
	F(nvgt_result, script_load_file, (handle e, text path, handle* s), (ENGINE, path, (nvgt_script**)s)) \
	F(nvgt_result, script_load_string, (handle e, text name, text code, size_t length, handle* s), (ENGINE, name, code, length, (nvgt_script**)s)) \
	F(nvgt_result, script_release, (handle s), (SCRIPT)) \
	F(nvgt_result, script_run, (handle s, char** arguments, size_t count, int32_t* code), (SCRIPT, (const char* const*)arguments, count, code)) \
	F(nvgt_result, script_start, (handle s, char** arguments, size_t count, int32_t* running, int32_t* code), (SCRIPT, (const char* const*)arguments, count, running, code)) \
	F(nvgt_result, script_iterate, (handle s, int32_t* running, int32_t* code), (SCRIPT, running, code)) \
	F(nvgt_result, script_stop, (handle s, int32_t* code), (SCRIPT, code)) \
	F(nvgt_result, script_execute, (handle s, text code, text type, nvgt_value* result), (SCRIPT, code, type, result)) \
	F(nvgt_result, script_call, (handle s, text name, nvgt_value* arguments, size_t count, nvgt_value* result), (SCRIPT, name, arguments, count, result)) \
	F(nvgt_result, engine_call, (handle e, text name, nvgt_value* arguments, size_t count, nvgt_value* result), (ENGINE, name, arguments, count, result)) \
	F(nvgt_result, script_get_global, (handle s, text name, nvgt_value* value), (SCRIPT, name, value)) \
	F(nvgt_result, script_set_global, (handle s, text name, nvgt_value* value), (SCRIPT, name, value)) \
	F(nvgt_result, engine_get_global, (handle e, text name, nvgt_value* value), (ENGINE, name, value)) \
	F(nvgt_result, engine_set_global, (handle e, text name, nvgt_value* value), (ENGINE, name, value)) \
	F(nvgt_result, object_create, (handle e, handle s, text type, nvgt_value* arguments, size_t count, handle* o), (ENGINE, SCRIPT, type, arguments, count, (nvgt_object**)o)) \
	F(nvgt_result, object_release, (handle o), (OBJECT)) \
	F(nvgt_result, object_call, (handle o, text name, nvgt_value* arguments, size_t count, nvgt_value* result), (OBJECT, name, arguments, count, result)) \
	F(nvgt_result, object_get, (handle o, text name, nvgt_value* value), (OBJECT, name, value)) \
	F(nvgt_result, object_set, (handle o, text name, nvgt_value* value), (OBJECT, name, value)) \
	F(nvgt_result, object_get_type, (handle o, nvgt_value* name), (OBJECT, name)) \
	F(nvgt_result, audio_create, (handle e, uint32_t flags, int32_t rate, int32_t channels, handle* o), (ENGINE, flags, rate, channels, (nvgt_object**)o)) \
	F(nvgt_result, audio_set_default, (handle o), (OBJECT)) \
	F(nvgt_result, audio_read, (handle o, float* frames, uint64_t count, uint64_t* read), (OBJECT, frames, count, read)) \
	F(nvgt_result, audio_set_listener, (handle o, uint32_t index, float* position, float* direction, float* up), (OBJECT, index, position, direction, up)) \
	F(nvgt_result, mixer_create, (handle e, handle audio, handle* o), (ENGINE, (nvgt_object*)audio, (nvgt_object**)o)) \
	F(nvgt_result, sound_create, (handle e, handle audio, handle* o), (ENGINE, (nvgt_object*)audio, (nvgt_object**)o)) \
	F(nvgt_result, sound_load, (handle o, text path, handle pack), (OBJECT, path, (nvgt_object*)pack)) \
	F(nvgt_result, sound_stream, (handle o, text path, handle pack), (OBJECT, path, (nvgt_object*)pack)) \
	F(nvgt_result, sound_load_memory, (handle o, void* data, size_t size), (OBJECT, data, size)) \
	F(nvgt_result, sound_load_pcm, (handle o, void* samples, size_t size, int32_t format, int32_t rate, int32_t channels), (OBJECT, samples, size, format, rate, channels)) \
	F(nvgt_result, sound_play, (handle o, int32_t looping), (OBJECT, looping)) \
	F(nvgt_result, sound_pause, (handle o), (OBJECT)) \
	F(nvgt_result, sound_stop, (handle o), (OBJECT)) \
	F(nvgt_result, sound_seek, (handle o, uint64_t milliseconds), (OBJECT, milliseconds)) \
	F(nvgt_result, sound_get_time, (handle o, uint64_t* position, uint64_t* length), (OBJECT, position, length)) \
	F(nvgt_result, sound_get_playing, (handle o, int32_t* playing), (OBJECT, playing)) \
	F(nvgt_result, mixer_set_volume, (handle o, float x), (OBJECT, x)) \
	F(nvgt_result, mixer_set_pan, (handle o, float x), (OBJECT, x)) \
	F(nvgt_result, mixer_set_pitch, (handle o, float x), (OBJECT, x)) \
	F(nvgt_result, mixer_set_position, (handle o, float x, float y, float z), (OBJECT, x, y, z)) \
	F(nvgt_result, mixer_set_parent, (handle o, handle parent), (OBJECT, (nvgt_object*)parent)) \
	F(nvgt_result, speech_speak, (handle e, text words, int32_t interrupt), (ENGINE, words, interrupt)) \
	F(nvgt_result, speech_stop, (handle e), (ENGINE)) \
	F(nvgt_result, speech_get_screen_reader, (handle e, nvgt_value* name), (ENGINE, name)) \
	F(nvgt_result, pack_open, (handle e, text path, text key, handle* o), (ENGINE, path, key, (nvgt_object**)o)) \
	F(nvgt_result, pack_create, (handle e, text path, text key, handle* o), (ENGINE, path, key, (nvgt_object**)o)) \
	F(nvgt_result, pack_add_file, (handle o, text path, text name), (OBJECT, path, name)) \
	F(nvgt_result, pack_add_memory, (handle o, text name, void* data, size_t size), (OBJECT, name, data, size)) \
	F(nvgt_result, pack_read, (handle o, text name, nvgt_value* data), (OBJECT, name, data)) \
	F(nvgt_result, pack_close, (handle o), (OBJECT))
/* These return nothing or need a callback. */
#define NVGT_OTHER_FUNCTIONS(F) F(set_error) F(value_clear) F(engine_create) F(engine_register_function)

#define DECLARE(result, name, parameters, arguments) result go_##name parameters;
NVGT_FUNCTIONS(DECLARE)
#undef DECLARE
void go_set_error(int32_t code, text message);
void go_value_clear(nvgt_value* value);
nvgt_result go_engine_create(uintptr_t log, handle* e); /* Without a log function if it's 0. */
nvgt_result go_engine_register_function(handle e, text declaration, uintptr_t function);
int go_is_main_thread(void); /* Whether this is the one that has created the engine. */

/* Returns NULL, or what went wrong, which must be freed. */
char* go_load(text path, int is_file);
#endif
