#include "native.h"
#include "_cgo_export.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
	#include <windows.h>
#else
	#include <dlfcn.h>
#endif

#define POINTER(result, name, parameters, arguments) static __typeof__(nvgt_##name)* p_##name;
NVGT_FUNCTIONS(POINTER)
#define OTHER_POINTER(name) static __typeof__(nvgt_##name)* p_##name;
NVGT_OTHER_FUNCTIONS(OTHER_POINTER)

#define WRAPPER(result, name, parameters, arguments) result go_##name parameters { return p_##name arguments; }
NVGT_FUNCTIONS(WRAPPER)
void go_set_error(int32_t code, text message) { p_set_error(code, message); }
void go_value_clear(nvgt_value* value) { p_value_clear(value); }

static __thread int main_thread = 0;
int go_is_main_thread(void) { return main_thread; }
static void NVGT_CALL on_log(void* user_data, int32_t level, const char* message) { nvgtGoLog((uintptr_t)user_data, level, (char*)message); }
static nvgt_result NVGT_CALL on_call(void* user_data, nvgt_value* arguments, size_t count, nvgt_value* result) { return nvgtGoCall((uintptr_t)user_data, arguments, count, result); }
nvgt_result go_engine_create(uintptr_t log, handle* e) {
	nvgt_options options = {sizeof(nvgt_options), 0, log ? on_log : NULL, (void*)log};
	const nvgt_result r = p_engine_create(&options, (nvgt_engine**)e);
	if (r == NVGT_OK) main_thread = 1;
	return r;
}
nvgt_result go_engine_register_function(handle e, text declaration, uintptr_t function) { return p_engine_register_function(ENGINE, declaration, on_call, (void*)function); }

static char* describe(const char* text, const char* detail) {
	const size_t size = strlen(text) + strlen(detail) + 1;
	char* result = malloc(size);
	if (result) snprintf(result, size, "%s%s", text, detail);
	return result;
}
#ifdef _WIN32
static void* find(void* library, const char* name) { return (void*)GetProcAddress((HMODULE)library, name); }
#else
static void* find(void* library, const char* name) { return dlsym(library, name); }
#endif
char* go_load(text path, int is_file) {
	void* library;
	char number[32];
	#ifdef _WIN32
	wchar_t wide[32768];
	if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, 32768)) return describe(path, ": invalid path");
	library = LoadLibraryExW(wide, NULL, is_file ? LOAD_WITH_ALTERED_SEARCH_PATH : LOAD_LIBRARY_SEARCH_DEFAULT_DIRS); /* The second one searches the folder of the program and that of the system, but not the current one. */
	if (!library) {
		snprintf(number, sizeof(number), ": Windows error %lu", GetLastError());
		return describe(path, number);
	}
	#else
	(void)is_file;
	(void)number;
	library = dlopen(path, RTLD_NOW);
	if (!library) return describe("", dlerror());
	#endif
	p_get_api_version = find(library, "nvgt_get_api_version");
	if (!p_get_api_version) return describe(path, " isn't the NVGT library");
	if (p_get_api_version() >> 16 != NVGT_LIBRARY_API_VERSION >> 16 || p_get_api_version() < NVGT_LIBRARY_API_VERSION) return describe(path, ": this version of the interface isn't supported");
	#define FIND(name) if (!(p_##name = find(library, "nvgt_" #name))) return describe(path, " has no function nvgt_" #name);
	#define FIND_WRAPPED(result, name, parameters, arguments) FIND(name)
	NVGT_FUNCTIONS(FIND_WRAPPED)
	NVGT_OTHER_FUNCTIONS(FIND)
	return NULL;
}
