# Using NVGT from other languages
NVGT can be built as a shared library, which programs written in C, C++, Python, C#, Rust or any other language that can call C functions load to use the engine. The file is called nvgt.dll on Windows, libnvgt.so on Linux and libnvgt.dylib on macOS.

With this library, a program can:

* load scripts, call their functions and read and change their variables,
* offer functions of its own to scripts,
* create and use objects of any class, whether it is built into NVGT or belongs to a script,
* play and mix sounds in 3 dimensions, read and write packs, and speak through the screen reader, without writing any script.

The library can't compile a script into an executable. Nothing in it opens a window or a message box by itself, only a script that asks for one does so.

## Building the library
Each release of NVGT has the library as a separate file, nvgt_<version>_library_<platform>, which is a .zip or .tar.gz. It contains the library, nvgt.lib on Windows, the header nvgt_library.h, the directory include, the examples and the bindings for other languages.

To build it yourself, follow the page about building NVGT for your system, and add the option NVGT_LIBRARY to the first command:

```
cmake --preset windows -DNVGT_LIBRARY=ON
cmake --build --preset windows --target nvgt_library_publish
```

The second command only builds the library, leave out the target to build everything. The library is copied to the release directory. On Windows, the file nvgt.lib that a C or C++ program is linked with stays in bin/library in the build directory.

Everything that the library offers is declared and described in library/nvgt_library.h. The directory library/example contains a complete program in C, and one in Python with classes that you can use in your own programs.

The directory library/bindings contains ready-made bindings for C#, Rust, Java and Go. They release objects, turn errors into exceptions or results of the language, convert values, and let scripts call functions of your program. Its readme.md tells how to add one to your program and what to know about threads. `python library/bindings/test.py path_to_the_library` tests those whose tools are installed.

Ship the library with your program. A directory called include next to the library is searched for the files that scripts include, and a directory called lib for plugins.

## A first program
This program in C calls a function of a script:

```c
#include <stdio.h>
#include <nvgt_library.h>

int main(void) {
	nvgt_engine* engine;
	nvgt_script* script;
	nvgt_value arguments[2], result;
	if (nvgt_engine_create(NULL, &engine) != NVGT_OK) {
		printf("%s\n", nvgt_get_last_error_text());
		return 1;
	}
	if (nvgt_script_load_string(engine, "sums.nvgt", "int add(int a, int b) { return a + b; }", SIZE_MAX, &script) == NVGT_OK) {
		arguments[0] = nvgt_int(2);
		arguments[1] = nvgt_int(3);
		if (nvgt_script_call(script, "add", arguments, 2, &result) == NVGT_OK) printf("%d\n", (int)result.as.integer);
	}
	nvgt_engine_destroy(engine);
	return 0;
}
```

## Errors
Almost every function returns a number, which is 0, or NVGT_OK, if it succeeded. nvgt_get_last_error_text() then tells why a function failed. The numbers below 1000 mean the same as those that get_last_error() returns in scripts. There are a few more:

* NVGT_ERROR_INVALID_HANDLE: a script, an object or the engine was already released, or the handle is of another kind.
* NVGT_ERROR_COMPILATION: the script contains errors, and the text lists them.
* NVGT_ERROR_EXCEPTION: the script threw an exception and didn't catch it. The text says which one and where.
* NVGT_ERROR_EXITED: the script called exit(). This never ends your program, only the call. nvgt_get_exit_code() returns the number that the script gave.

The last error belongs to the thread on which the function was called, and a function that succeeds doesn't change it.

An exception in a coroutine, or in a thread that a script has started, can't be returned by any function. It is given to the log callback in the options of nvgt_engine_create instead, as are the warnings of the compiler. While nvgt_script_run is running, such an exception ends the script as it does in NVGT, and is returned.

## Values
Arguments, results and variables are passed in the structure nvgt_value, which holds a boolean, a number, a string, an object or nothing. The functions nvgt_bool, nvgt_int, nvgt_uint, nvgt_float, nvgt_string, nvgt_bytes, nvgt_handle and nvgt_null in the header fill it.

A number is converted to the type that the script expects, but only if it fits: passing 300 for a uint8, or 1.5 for an int, is an error.

Strings are UTF-8, which is also true for the paths of files. The length is always given, because a string in a script can contain any bytes, but there is a 0 after the last byte.

These rules tell who releases a string or an object:

* What you pass to the library stays yours. It is copied if it's needed for longer than the call.
* What the library stores in a value for you is released with nvgt_value_clear. Calling this for any other value does no harm.
* An object that a function returns through a pointer to nvgt_object* is released with nvgt_object_release.
* nvgt_engine_destroy releases all scripts and objects. Clear the strings that you still have with nvgt_value_clear, this also works afterwards.

Never release memory of the library with free() or a similar function of your own language.

## Calling functions
nvgt_script_call calls a function of a script, nvgt_engine_call one that is built into NVGT, and nvgt_object_call a method of an object. If there are several functions with the same name, the one that suits the arguments best is called. If this isn't clear, you get an error and must give the declaration instead of the name, for example "string describe(int64)".

Arguments that have a default value can be left out at the end. If the function has &out or &inout parameters, their new values replace your arguments, which you must then clear.

nvgt_script_execute compiles and executes statements as if they were in a function of the script. Use it for anything that has no function of its own.

If a parameter accepts any type, which is declared as ?&in or ?&out, a number is passed as an int64, uint64 or double, a string as a string and an object as what it is. For ?&out, the type of the value that you pass tells which one you want, for example nvgt_int(0).

nvgt_script_run runs a complete program, and returns when it has ended.

## Running a program from your own loop
A script can define app_iterate and the other callbacks instead of main, see the page about the application callbacks. nvgt_script_run runs such a script too. If your program has a main loop of its own, use these functions instead:

```c
int32_t running, exit_code;
nvgt_result r = nvgt_script_start(script, NULL, 0, &running, &exit_code);
while (r == NVGT_OK && running) {
	/* Whatever else your program does, and a short wait. */
	r = nvgt_script_iterate(script, &running, &exit_code);
}
```

* nvgt_script_start sets ARGS and calls app_init.
* nvgt_script_iterate processes events and gives them to app_event, continues coroutines, and calls app_iterate once. It doesn't wait, so your loop determines the speed. nvgt_engine_update isn't needed meanwhile, and returns NVGT_ERROR_INVALID_STATE.
* nvgt_script_stop ends the script before it does so itself. app_quit receives APP_SUCCESS.

As soon as running is 0, or an exception was returned, app_quit and on_exit were already called and there is nothing left to stop. You can start the script again, but its global variables keep their values.

Only one script can run at a time. In between, you can still call functions of this and other scripts. If such a call uses exit(), only the call ends. Destroying the engine ends a script that is still running without calling app_quit, so call nvgt_script_stop before.

## Offering functions to scripts
Before you load a script, declare the functions that it can call:

```c
static nvgt_result NVGT_CALL get_score(void* user_data, nvgt_value* arguments, size_t argument_count, nvgt_value* result) {
	*result = nvgt_int(1000 * arguments[0].as.integer);
	return NVGT_OK;
}

nvgt_engine_register_function(engine, "int get_score(int level)", get_score, NULL);
```

To make the function throw an exception in the script, call nvgt_set_error with a text and return anything but NVGT_OK. The name can begin with a namespace, as in "int game::get_score(int level)".

### Parameters of any type
A parameter that is declared as `const ?&in` accepts anything that a script passes. Look at the type of the value that you receive, or call nvgt_get_argument_type for the exact one, such as "uint8" or "vector". If the script passes null, the value is of type NVGT_TYPE_NULL. Use `const ?&in` rather than `?&in`, because the latter copies objects, and some can't be copied.

With `?&out`, a function can return a value of the type that the script wants. What you store is converted to it, and if this isn't possible, the script gets an exception:

```c
/* bool load_setting(const string&in name, ?&out value) */
static nvgt_result NVGT_CALL load_setting(void* user_data, nvgt_value* arguments, size_t argument_count, nvgt_value* result) {
	arguments[1] = nvgt_int(80);
	*result = nvgt_bool(1);
	return NVGT_OK;
}
```

`?&inout` isn't supported.

### Results that are references
A function that returns `int&` lets the script read and change a variable of your program, as in `score() += 10;`. The script accesses it after your function has returned, so NVGT must know that the memory still exists. For this reason, you can't return the address of a variable of your own, but only one that the library has created:

```c
static nvgt_object* score;

static nvgt_result NVGT_CALL get_score(void* user_data, nvgt_value* arguments, size_t argument_count, nvgt_value* result) {
	*result = nvgt_handle(score);
	return NVGT_OK;
}

/* ... */
nvgt_value start = nvgt_int(0);
nvgt_variable_create(engine, "int", &start, &score);
nvgt_engine_register_function(engine, "int& score()", get_score, NULL);
```

nvgt_variable_get and nvgt_variable_set read and change it from your program, and nvgt_object_release releases it. A script that is still using the variable can finish doing so. Create each variable once and return it every time. One that you create for each call is only released when the function that the script was called with ends, which can be never in the case of main.

The type of the variable must be exactly that of the reference. Numbers, booleans, enumerations, strings, value types such as vector and handles such as `sound@&` are possible. nvgt_engine_register_function returns NVGT_ERROR_NOT_SUPPORTED for others:

* References to objects that are always used through handles, such as `sound&`. Return `sound@` instead.
* References to `ref`.

As in any language, a variable that is changed on one thread while a script uses it on another needs protection, for example with a mutex.

### What such a function may do

Your function may call the library, including the script that has called it. It can't destroy the engine or run another main function. It must return normally: an exception of C++ or another language, or longjmp, must not leave it.

### Which script has called it
A function can treat scripts differently, for example to give each add-on a folder of its own. nvgt_get_calling_script returns the script whose code has called it, which is the same pointer as from nvgt_script_load_file or nvgt_script_load_string:

```c
static nvgt_result NVGT_CALL save(void* user_data, nvgt_value* arguments, size_t argument_count, nvgt_value* result) {
	nvgt_script* caller;
	if (nvgt_get_calling_script(&caller) != NVGT_OK || caller != trusted_script) {
		nvgt_set_error(NVGT_ERROR_ACCESS_DENIED, "this script can't save");
		return NVGT_ERROR_ACCESS_DENIED;
	}
	/* ... */
	return NVGT_OK;
}
```

* If no script has called the function directly, this fails with NVGT_ERROR_NOT_FOUND. This happens if your program uses nvgt_engine_call, or if a script passes the function to async. As in the example, refuse what isn't for everyone in this case.
* A script can call a function of yours while its global variables are initialized. The function that loads the script hasn't returned yet then, but has already stored the pointer.
* Shared functions and classes belong to the script that was loaded first, even if another one calls them.

## Limiting what scripts can do
A script can normally do everything that your program can, such as deleting files. If players can write scripts for your program, choose what is allowed before you load them:

```c
const char* rules[] = {"group:core", "group:time", "random", "get_score"};
nvgt_engine_set_script_permissions(engine, rules, 4);
nvgt_script_load_file(engine, "addon.nvgt", &addon);
nvgt_engine_set_script_permissions(engine, NULL, 0); /* No limits for the next scripts. */
```

The rules are those of the method set_permissions of the script_module class, whose page lists the groups. They can also name functions that you have registered, or all of them with "group:library". Register your functions and load plugins first, as a rule that means nothing is an error. An array without any rules only allows the language itself.

A script that uses anything else isn't loaded, and you get NVGT_ERROR_ACCESS_DENIED with a text that says what isn't allowed and where. It also can't use #include or #pragma, because these read files and change settings. The limits stay with a script: they also apply to nvgt_script_execute, and don't change when you set others later.

Your own functions can do everything, so check what a script passes to them. Permissions limit neither the time that a script needs nor its memory. Run it in a process of its own if it could try to block your program, see below.

## Coroutines
A coroutine that a script creates while you call one of its functions continues when the script calls yield() and whenever you call nvgt_engine_update. Call this function regularly, for example 100 times per second in the main loop of a game. It also releases objects that refer to each other. nvgt_script_run does this itself.

## Threads
The thread that calls nvgt_engine_create is the main thread. The following can only be done there, and returns NVGT_ERROR_INVALID_STATE on others:

* destroying and updating the engine, setting options, loading plugins and registering functions,
* loading, releasing and running scripts, and nvgt_script_execute.

Everything else can be called on any thread: calling functions, variables, objects, sounds, packs and speech. The library doesn't protect the variables of your script from being used by several threads at once, this is up to you or the script, as it is for threads that a script creates. Variables of a script can't be set safely on one thread while a function that uses them is running on another.

A function that you registered is called on the thread that runs the script, which is another one if the script uses async or a thread. The log callback can also be called on any thread, but not on 2 at once.

nvgt_engine_destroy aborts what other threads are still executing. If one doesn't stop within a second, such as when it is inside a function of yours, it returns NVGT_ERROR_TIMEOUT and the engine continues to exist. The scripts that were aborted don't continue.

## Only one engine
There can only be one engine at a time in a process, because NVGT keeps its state in global variables. nvgt_engine_create returns NVGT_ERROR_ALREADY_EXISTS for a second one. This is rarely a limitation, as you can load as many scripts as you like into one engine. They have separate variables and functions, but share things such as the default audio engine, the window and the state of the keyboard. Use several processes if you need more separation.

library/example/processes.py shows this in Python: it runs each script in a process of its own, calls its functions through a pipe, and ends and restarts the process of a script that never returns, while the other one continues to work. The same is possible in any language, as the library doesn't need to know about it.

You can destroy the engine and create another one as often as you like. The new one begins with the original settings: what scripts have changed, such as ssl_verify_certificates, legacy_input_mode the names of keys or the materials of physics, is forgotten. A hint of SDL that your own program has set is also forgotten if it uses the same copy of SDL. A few things stay as they are until your program ends: the library itself can't be unloaded, plugins remain loaded, and roughly as much memory as an empty script needs isn't given back.

Destroy the engine before your program ends if you use sound.

## Differences from nvgt
* The current directory isn't changed to that of the script, so relative paths that a script opens start at the current directory of your program. Files that a script includes are still searched for next to it.
* Configuration files, such as those with the extension properties or .nvgtrc, aren't read. Use nvgt_engine_set_option.
* What a script prints is written to the standard output of your program.
* `#pragma namespace` isn't available, because the engine is already set up when the script is loaded.
* The callbacks app_init, app_iterate, app_event and app_quit are only called by nvgt_script_run, or by nvgt_script_start and the functions that belong to it.
* The debugger, script_reload() and the bundling of files aren't available.
* On Windows, call nvgt_engine_create on a thread where windows can be created if your scripts show one.

## Audio
The functions that begin with nvgt_audio, nvgt_mixer and nvgt_sound cover what most programs need. They work with objects of the classes audio_engine, mixer and sound, so you can use everything else that is described for these classes through nvgt_object_call, nvgt_object_get and nvgt_object_set. You can also pass them to scripts and get them from scripts.

This plays a sound that is 3 units to the left of the listener:

```c
nvgt_object* sound;
nvgt_sound_create(engine, NULL, &sound);
nvgt_sound_load(sound, "door.ogg", NULL);
nvgt_mixer_set_position(sound, -3, 0, 0);
nvgt_sound_play(sound, 0);
```

If your program already has its own audio output, create an audio engine with NVGT_AUDIO_NO_DEVICE and fetch what it plays with nvgt_audio_read, as floating point samples. nvgt_audio_set_default makes the sounds of scripts use it too. No audio device is opened then, as long as you call it before anything uses the default one.

## Versions
nvgt_get_api_version returns the version of the interface, with the major number in the upper 16 bits. A program continues to work with a newer library as long as the major number is the same. If you load the library while your program is running, check this number first. Version 1.1 added parameters of any type, variables for results that are references, and the functions that run a script from your own loop. Version 1.2 added nvgt_engine_set_script_permissions and nvgt_get_calling_script.

The structure nvgt_options begins with its own size, so that members can be added at its end. Set struct_size to sizeof(nvgt_options), and everything that you don't use to 0.

## Licenses
The library contains the same components as NVGT itself, so their licenses apply to a program that ships with it, see the page about the license agreement. Most of them only ask you to include their text. Prism, which speaks through screen readers, is under the Mozilla Public License 2.0, and contains the interface of NVDA's controller client, which is under the GNU Lesser General Public License 2.1. libplist and libarchive, which nvgt needs to compile games, aren't part of the library. Plugins can add components of their own, such as libgit2 in the git plugin or the proprietary BASS in legacy_sound.
