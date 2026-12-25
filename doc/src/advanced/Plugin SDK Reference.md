# Plugin SDK Reference
This page describes everything that the header src/nvgt_plugin.h offers to a plugin written in C++. If you haven't written a plugin yet, begin with Plugin Creation.

The header needs angelscript.h and the C++ standard library, but nothing else from NVGT's source code. Some functions for audio use classes that are only declared here. To call their methods, also include src/sound_nodes.h, as the plugin in plugin/phonon does.

## The entry point
Each plugin defines one function with the macro `plugin_main`:

`plugin_main(nvgt_plugin_shared* shared) { ... }`

Return true if the plugin is ready and false if not. In the second case the script isn't run. NVGT calls this function each time it starts a script that uses the plugin, and also when a script is compiled. For this reason don't start anything here that is only useful while a game runs.

The macro also creates a second function that tells NVGT the version of the interface, so use it in one source file only.

### nvgt_plugin_shared
The argument of the entry point. It's only valid until the function returns, so don't keep the pointer.
* `int version`: the version of the interface that NVGT uses.
* `asIScriptEngine* script_engine`: the AngelScript engine, with which you register your functions and classes. NVGT's own functions and types are registered already, so you can use types such as `sound@` in your declarations.
* `asIThreadManager* script_thread_manager`: used by `prepare_plugin`.
* `void* user`: an optional pointer for custom builds of NVGT that pass one to load_nvgt_plugin. It's null in normal builds.

The other members begin with f_ and are the pointers from which `prepare_plugin` fills in the functions below.

### prepare_plugin
`bool prepare_plugin(nvgt_plugin_shared* shared);`

Makes all of the functions on this page available. Call it before anything else in the entry point, and return false if it does. This only happens if the versions differ.

## Defines
Set these before you include the header.
* `NVGT_PLUGIN_STATIC`: the name of the plugin, if it's to be linked into NVGT rather than loaded from a shared library. The macro nvgt_add_plugin of the build does this for you.
* `NVGT_PLUGIN_INCLUDE`: define this in all source files of a shared plugin except the one with `plugin_main`. The functions are then only declared, not defined a second time.
* `NVGT_BUILDING`: for NVGT itself. Never define this in a plugin.

The header defines `NVGT_PLUGIN_API_VERSION`, which was 9 when this page was written.

In nvgt_config.h of a custom build, the macro `static_plugin(name)` registers a plugin that was linked statically.

## Memory, references and threads
* A shared plugin and NVGT may each contain their own C++ runtime library. Always free an object in the module that created it. For script objects this happens by itself, because the release method belongs to the class. Strings can be passed in both directions if the plugin is built with the same compiler and the same kind of build, release or debug, as NVGT.
* Objects that NVGT creates for you begin with one reference that belongs to you. Release it when you no longer need the object, or return it to the script as a handle without calling duplicate.
* A declaration with `@+`, as in `sound@+`, makes AngelScript manage the references of the argument. Without the plus sign, your function must release each handle that it receives.
* Functions called by the script run in the thread of the script. Don't let C++ exceptions leave them. Use SetException to report an error, as shown in Plugin Creation.
* If a thread of your own runs AngelScript functions, call `asThreadCleanup()` before it ends. NVGT's functions for the window and input may only be called from the main thread.
* Audio processing runs in the thread of the sound device. It must be quick, and must neither wait for other threads nor call scripts. Use atomic variables for the values that a script changes meanwhile.

## AngelScript functions
These are the functions of angelscript.h that don't belong to a class. They work as described in the manual of AngelScript:
* `const char* asGetLibraryVersion();` and `const char* asGetLibraryOptions();`
* `asIScriptContext* asGetActiveContext();`
* `int asPrepareMultithread(asIThreadManager* manager);`
* `void asAcquireExclusiveLock();` and `void asReleaseExclusiveLock();`
* `void asAcquireSharedLock();` and `void asReleaseSharedLock();`
* `int asAtomicInc(int& value);` and `int asAtomicDec(int& value);`
* `int asThreadCleanup();`
* `void* asAllocMem(size_t size);` and `void asFreeMem(void* memory);`

`prepare_plugin` has already called asPrepareMultithread. Functions that aren't in this list, such as asCreateScriptEngine, aren't available to a shared plugin.

## General functions
* `void nvgt_wait(int ms);`: the function `wait` of scripts. Call it in the main thread only.
* `void refresh_window();`: processes window events and updates input, without waiting.
* `uint64_t ticks(bool secure);` and `uint64_t microticks(bool secure);`: milliseconds or microseconds since NVGT was started. The argument selects the clock, as in the functions of the same name in scripts. There is no default value here.
* `bool running_on_mobile();`: true on Android and iOS.
* `std::string string_aes_encrypt(const std::string& plaintext, std::string key);` and `std::string string_aes_decrypt(const std::string& ciphertext, std::string key);`: the functions of the same name in scripts. The second normally returns an empty string if the key is wrong.
* `void nvgt_bundle_shared_library(const std::string& libname);`: adds a further shared library to the bundle when a script is compiled. Pass the name without directory and extension, for example "git2". It does nothing in a compiled game.
* `void nvgt_register_shutdown_notification(nvgt_plugin_shutdown_callback* callback);`: asks NVGT to call a function of the form `void callback()` when it shuts down, before its subsystems do. The callback that was registered last is called first. Registering the same one again has no effect.
* `void nvgt_set_last_error(asIScriptEngine* engine, int code, const std::string& text);`: tells scripts why a function of your plugin failed, through `get_last_error()` and `get_last_error_text()`. Call it just before you return false or null. The codes are in the enum `last_error_code` of the header and have the same names as in scripts. Don't call it before throwing an exception, or if the function succeeds. In versions of NVGT that don't have this yet, it does nothing.

## Files and streams
* `void* nvgt_datastream_create(std::ios* stream, const std::string& encoding, int byteorder);`: creates a `datastream` for the script around a C++ stream that you allocated with new. Register your function with the return type `datastream@`. The encoding is usually empty, and 1 is the byte order of the computer.
* `std::ios* nvgt_datastream_get_ios(void* stream);`: returns the C++ stream of a `datastream` that a script has passed to you. Cast it to std::istream or std::ostream with dynamic_cast, which gives null if the stream can't be read or written.
* `bool find_embedded_pack(std::string& filename, uint64_t& file_offset, uint64_t& file_size);`: finds a pack that was embedded with `#pragma embed`. If the name begins with an asterisk, this function replaces it with the name of the file that really contains the pack and returns true. In a compiled game it also sets the offset and the size of the pack within that file. When a script is run from its source code these two aren't changed, so set them to 0 before the call. The result is false for all other names, which are then ordinary files.

### pack_interface
The base class for packs, or anything else from which NVGT's sound functions should load files. The class counts its own references with `duplicate()` and `release()`, beginning with 1. Override these methods:
* `const pack_interface* make_immutable() const`: returns a new object that reads the same data. The sound system uses this copy from other threads for as long as it needs it, so it must not depend on the original staying open.
* `const pack_interface* get_mutable() const`: returns the original object of such a copy with one more reference.
* `std::istream* get_file(const std::string& filename) const`: returns a new stream with the contents of a file, or null if there is no such file. The caller deletes it.
* `bool get_is_active() const`: true if a pack is open. The sound functions load from the disk instead if this is false.
* `const std::string get_pack_name() const`: a name that is different for each pack.

To let scripts pass your class to `sound::load()` and other functions with a `pack_interface@` argument, register a conversion. For a class my_pack this is:
```
engine->RegisterObjectMethod("my_pack", "pack_interface@ opImplCast()", asFUNCTION((pack_interface::op_cast<my_pack, pack_interface>)), asCALL_CDECL_OBJFIRST);
engine->RegisterObjectMethod("pack_interface", "my_pack@ opCast()", asFUNCTION((pack_interface::op_cast<pack_interface, my_pack>)), asCALL_CDECL_OBJFIRST);
```
The file extra/plugin/integrated/sqlite/pack.cpp is a complete example.

## Audio nodes
A node is a part of the audio graph, such as an effect. NVGT creates the node itself, and your plugin provides the processing with a class derived from `audio_plugin_node_interface`:
* `void process(audio_plugin_node_interface* node, const float** frames_in, unsigned int* frame_count_in, float** frames_out, unsigned int* frame_count_out)`: reads and writes the samples. There is one pointer for each bus. The samples of the channels are interleaved, and a node has as many channels as its engine. Set the counts to the number of frames that you have read and written if it isn't all of them. Called in the audio thread.
* `void on_node_destroyed(plugin_node* node)`: called once when the node is gone and `process` won't be called again. If you allocated your object for this node, delete it here.

These functions belong to it:
* `plugin_node* nvgt_audio_plugin_node_create(audio_plugin_node_interface* impl, unsigned char input_bus_count, unsigned char output_bus_count, unsigned int flags, audio_engine* engine);`: creates a node. An effect usually has one bus for input and one for output. The flags are those that miniaudio calls ma_node_flags, such as 0 or MA_NODE_FLAG_CONTINUOUS_PROCESSING for effects that continue to sound after their input ends. Throws std::runtime_error on failure.
* `audio_plugin_node_interface* nvgt_audio_plugin_node_get(plugin_node* node);`: returns your object again.
* `void nvgt_audio_plugin_node_register(const std::string& nodename);`: registers a script class with this name that has the methods of `audio_node`. Functions of yours can then return plugin_node pointers as handles to it.
* `audio_engine* nvgt_get_default_audio_engine();`: returns the engine that scripts know as `sound_default_engine`, and starts the sound system if necessary. The result is null if that fails.

## Panners and attenuators
These determine how a sound in 3d space is placed and how it becomes quieter with distance. A script selects them with `set_3d_panner()` and `set_3d_attenuator()` of a sound.
* `int nvgt_register_audio_panner(nvgt_spatializer_component_factory* factory, bool default_enabled);`: registers a panner and returns the number by which scripts select it, or -1 if the factory is null. Give this number to scripts as a global property.
* `int nvgt_register_audio_attenuator(nvgt_spatializer_component_factory* factory, bool default_enabled, nvgt_audio_attenuation_function* attenuation);`: the same for an attenuator. The last argument can be null. It's a function of the form `float f(const audio_spatialization_parameters& params, float distance)` that returns the gain at a distance, which NVGT needs to calculate the volume without playing anything.
* `float nvgt_get_audio_attenuation(int attenuator_id, const audio_spatialization_parameters* params, float distance);`: returns the gain at a distance for any attenuator. If it has no function for this, the curve of the basic attenuator is used. Returns 1 if params is null.
* `spatializer_component_node* nvgt_audio_spatializer_component_create(audio_plugin_spatializer_component_interface* impl, audio_spatializer* spatializer, audio_engine* engine, unsigned int input_channels, unsigned int output_channels);`: creates the node that a factory must return. A channel count of 0 means the number that the engine has. NVGT deletes your object together with the node, also if this function fails and returns null.

A factory has the form `spatializer_component_node* f(audio_spatializer* spatializer, audio_engine* engine)`. It's called for each sound that uses the component, and may return null if it can't create one.

The class `audio_plugin_spatializer_component_interface` in sound_nodes.h has one method, `process`, which works like that of a node but also receives the current positions, distances and settings in an `audio_spatialization_parameters`.

## 3d reverb
`reverb3d* nvgt_reverb3d_create_with_handler(reverb3d_attachment_handler* handler, audio_node* reverb, mixer* destination, audio_engine* engine);`

Creates a `reverb3d` that lets your plugin process each source on its way to the reverb. The engine can be null for the default one. The reverb3d deletes the handler when it's destroyed. The handler, declared in sound_nodes.h, has two methods:
* `audio_node* create_attachment(reverb3d* verb, mixer* source)`: returns a new node with one input bus and two output buses. The first continues with the sound itself, the second goes to the reverb.
* `void update_attachment(reverb3d* verb, audio_node* attachment, const audio_spatialization_parameters& params)`: called in the audio thread with the current position of the source.

## Tracing rays
A plugin that simulates acoustics or vision can trace rays through a world without knowing how the world is stored. `physics_world` supports this.
* `nvgt_raycast_provider* nvgt_get_raycast_provider(void* object, int type_id);`: returns the provider for a script object, or null if its type has none. Release it when you are done. The object is the object itself, not a pointer to a handle. If your function has a generic argument (`?&in`) or a `ref@`, take care of this.
* `void nvgt_register_raycast_provider_type(int type_id, nvgt_raycast_provider_getter* getter);`: makes a type of your own usable in this way. The getter has the form `nvgt_raycast_provider* f(void* object)` and returns a provider with a new reference. Pass null to remove it again.

The class `nvgt_raycast_provider` has these methods:
* `void retain()` and `void release()`: count the references.
* `void closest_hits(int count, const nvgt_ray* rays, const float* min_distances, const float* max_distances, nvgt_ray_hit* hits)`: finds the first thing that each ray hits between the two distances.
* `void any_hits(int count, const nvgt_ray* rays, const float* min_distances, const float* max_distances, unsigned char* occluded)`: only tells whether there is something, with 1 or 0 for each ray.

Both may be called by many threads at once. If a maximum distance isn't greater than the minimum, closest_hits reports no hit for the ray, but any_hits reports 1.

The structures are:
* `nvgt_ray`: `origin` and `direction`, arrays of 3 floats. The direction must have a length of 1.
* `nvgt_ray_hit`: `distance`, which is INFINITY if nothing was hit, `triangle_index`, `object_index` and `material_index`, each -1 if unknown, `normal`, the direction in which the surface faces, and `material`.
* `nvgt_acoustic_material`: `absorption` and `transmission` with 3 values each for low, middle and high frequencies, and `scattering`. All are between 0 and 1. The pointer in a hit is valid until the same thread calls the provider again.

## Subsystem flags
The enum `NVGT_SUBSYSTEM` contains flags such as `NVGT_SUBSYSTEM_NET`. A script module can be denied access to parts of NVGT with them, see nvgt_subsystems.nvgt. Call `script_engine->SetDefaultAccessMask(flag)` before you register your functions to assign them to a subsystem. `NVGT_SUBSYSTEM_UNCLASSIFIED` is there for what doesn't fit elsewhere. This is also where everything ends up that a plugin registers without choosing a subsystem. The main script can always use it, but a script module only if its access mask includes this flag, or if no mask was ever set for it. Choose `NVGT_SUBSYSTEM_GENERAL` only for what is harmless, as nearly every script module can use it. A module that is limited with `script_module::set_permissions` instead can only use a plugin if it is allowed to by the name of the plugin, for which you don't need to do anything.
