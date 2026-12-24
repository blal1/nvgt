# To do list
NVGT is still a relatively young project with many areas that need improvement, and there are also several long-term goals for this project that are not yet realized. This document attempts to keep track of any intended development activity that has not yet taken place, both for existing NVGT developers and for anyone looking to find a way to help contribute to the engine. When you finish an item, please remove it from this list.

## User facing items
Items in this section generally affect end-users in some way and are not related directly to the codebase. Items may include classes we intend to add to the engine or areas of the website we wish to improve.

### Documentation
There has been absolutely loads of work so far put into documenting NVGT's API reference and feature set, but it can always be improved. Any contributions to the docs are welcome.

### Example games
There are a few samples in extra/samples, but we still need full runnable projects that can help get people started with NVGT, not just snippets for the docs. They should range from basic card game to small platformer to online client where people can walk around. We are limited to a public domain sound catalog for these.

### Speech Dispatcher and the `tts_voice` object
On Linux, `tts_voice` can speak through Speech Dispatcher, but only with its default voice and settings. The speechd engine in src/linux.cpp still needs to list and select voices, to provide the ranges for rate, pitch and volume that `tts_voice` converts from its own, and to report when speech has finished so that `speaking` and `speak_wait()` work.

### VSCode extension and debug adapter
A plan that has existed for some time is to create a VSCode extension for Angelscript that works with NVGT scripts. The engine can already dump a reference of everything registered in it, see script_dump_engine_configuration and src/as_predefined.cpp, which gives an extension what it needs for symbol lookup and intellisense.

The Angelscript debugger is only usable from the console at this time. Exposing it through the Debug Adapter Protocol would provide breakpoints, stepping, call stacks and variable inspection in VSCode and any other editor that supports the protocol.

### SDL dialog boxes
At the moment, we are using SDL's message box system to show simple dialogs rather than implementing it on our own. However, this implementation is not ideal for 3 reasons.
1. shortcuts with an ampersand don't work, we can't create a button called `&yes` that works with alt+y.
2. Copying text does not work with ctrl+c.
3. No internationalization, yes and no buttons are English on non-English windows.

Either we will see if SDL will improve message boxes soon, or switch to something else.

### Subscripting improvements
* NVGT allows a scripter to execute Angelscript code from within their Angelscript code, such as the python eval function. The user is given control of what builtin NVGT functions and classes these subscripts have access to, but it's still a bit rough. Basically Angelscript provides us with this 32 bit DWORD where we can map certain registered functions to bitflags and restrict access to them if a calling module's access bitmask doesn't include a flag the functions were registered with. However this means that we have 32 systems or switches to choose from, so either we need to assign builtin systems to them in a better way, or see if the config groups that the engine already registers its systems in can be used for permission control. C++ plugins in particular complicate this issue.
* Register asIScriptObject and asITypeInfo, for example as `script_object` and `script_type`, which would allow people to traverse script classes, read and write their properties and execute functions in them. This would also make it possible to serialize objects without the `dictionary@ opCast()` method and constructor that `dictionary.serialize()` needs today.
* Hot reloading: add something like `script_module.reload()` which rebuilds a module from changed source while keeping the values of global variables whose types did not change, so that a game can be adjusted without restarting it.

### Task scheduler
`async`, threads and coroutines are available, and `timer_queue` can delay and repeat callbacks, but nothing coordinates them. We want a `task_scheduler` that can also chain, wait for and cancel tasks on the main thread, so that game logic does not need a collection of timers.

### Game logic includes
Several building blocks are rewritten in nearly every game and should be provided as includes:
* state_machine.nvgt: states with enter, update and exit callbacks, plus transitions.
* behavior_tree.nvgt: AI for non-player characters.
* tween.nvgt: change values over time with easing, for volume, pan, pitch and positions.
* i18n.nvgt: translation catalogs with plural forms, parameters and fallback languages, which form.nvgt and menu.nvgt should also be able to use.
* save_game.nvgt: save slots with a format version, migration between versions, atomic writes and corruption detection. The Serialization Tutorial shows how to do parts of this by hand.

### Audio additions
* A compressor/limiter node with sidechain input, which also allows ducking music or ambience while speech is playing.
* Time stretching and pitch shifting that are independent of each other.
* Adaptive music: layers and transitions synchronized to beats or bars.

### Networking additions
* An HTTP and web socket server. Only the client side is available today.
* A datagram (UDP) socket and a listening TCP socket. `stream_socket` can only connect to something else.
* Remote procedure calls and state replication on top of the `network` object, including interpolation helpers.

### Physics additions
* Shape casts and overlap queries in `physics_world`, which only offers `cast_ray` for now.
* Sensors, bodies that report contacts without colliding, for trigger zones.
* Constraints such as hinges, sliders and springs, as well as mesh, height field and compound shapes. These are currently left out of the build on purpose because they add about 500 KB, so consider making them optional.

### Cryptography additions
* Digital signatures, for example Ed25519, to verify updates, packs and messages.
* A password hashing and key derivation function such as Argon2id. Key derivation in crypto.cpp uses Blake2b, which is fast and thus not appropriate for passwords. It is used for every encrypted pack and asset, so a slower function must be optional and existing files must remain readable.

### Motion sensors
SDL can report the gyroscope and accelerometer of phones and of some gamepads, but NVGT does not expose them yet.

### Separate documentation for public and development versions
Each change to the main branch updates both the latest development build on the releases page and the documentation on the website. The website should offer the docs of the last public version as well instead of showing the development version all the time, which is seriously confusing users of the public builds of the engine.

### get_last_error()
One area of NVGT that still needs heavy improvement is error handling. Some things use exceptions, some objects have a get_error function or a last_error property, while the backwards compatibility function get_last_error() is only set by input_box. We need to find a way to unify this as much as possible into one system, for example so that a script can find out why `file.open()` returned false.

### nvgt.dll
A very long-term goal is to export as much of the engine as possible into a cdll so that it's features can be integrated into anyone's programs in other languages.

### wrap more of Poco
Poco is a massive library with many useful classes that touch on many areas, from networking to our datetime facility to several other utilities. We want to wrap more of this library, including but not limited to:
* configuration facility, it supports various formats and is extensible.
* more sockets, see networking additions above. The dialog socket and raw socket are pretty low priority.
* Logging facility potentially. Do we need it or do I just think it's cool?
* Notification queues for interthread communication.

### audio_form rewrite
While the current audio form will always be here for backwards compatibility, it is unfortunately very old code which keeps gaining appendage after appendage after hack after hack in order to keep working properly. It is a nightmare to integrate into a game translation system, control objects are private, it's just getting harder to maintain. We need to provide a new audio form instead of encouraging people to use the existing one.

### package managers
This is a long-term goal, but consider figuring out how to create an apt repo / get on homebrew / other package managers for easy installs of NVGT.

### IOS
Games can be compiled for IOS, but this platform is new and has received far less testing than the others. Gestures, `tts_voice`, recording and interruptions such as phone calls need to be tried on real devices, and compiling and installing a game should be explained in the docs from beginning to end.

### Signing MacOS and IOS apps
App bundles generated by NVGT can be signed, but the developer of a game must do this with Apple's tools. The bundler could do it if an identity is configured.

### Android touchups
Android support is getting pretty stable, but there are a couple of areas that still need improvement. Sounds bundled as application assets should be playable without embedding a pack file, which needs to be confirmed or finished. The gesture support though functional is still young, and needs more testing and expansion.

## Code improvements
This section specifically lists tasks we wish to perform related to NVGT's c++ code, repository, or other backend. Other than performance, items here should rarely affect application functionality but are instead designed to allow developers to engage in a bit less painful wincing when reading or contributing to NVGT's code.

### types.h
Due to lack of experience towards the beginning of this project's development, our types are currently all over the place. There are random and completely unneeded mixes of asUINT, uint32_t, unsigned long, unsigned int, Poco::UInt32 and more all over the project. Instead we need to create types.h that define preferably types similar to angelscript (uint8, uint16, uint32, uint64) which we can use in the project, or at least we need to choose an existing set like Poco's or Angelscript's and stick with it consistently.

### Naming of globals
Along the same line, partly due to initial closed source intentions and also partly do to the use of sample Angelscript code, some of NVGT's global symbols are not named ideally. The best example right now is g_CommandLine vs. g_command_line_args. We need to decide on a scheme and stick to it unless forced by a dependency, and then do a quick symbol renaming session in vscode.

### Rewrite system_fingerprint.cpp
Currently we are using parts of an apache2 licensed library for system fingerprint generation. Not only is it a bit rough but it also uses several architecture specific assembly instructions at times when we probably don't need any. We should rewrite this to use our own system instead comprised of calls into Poco, SDL and other libraries that can return various bits of system information, or at the very least find a solid tiny dependency that can handle it for us. Legacy functions will still be provided.

### increased plugin security
Currently, one can achieve mischief by replacing a game's plugin dll with a hacked or modified version which uses the plugin's access to the underlying Angelscript engine to access sensitive information within a game's loaded bytecode. In the end we cannot prevent this entirely, as it's a given downside when developing a plugin system like this that is still extensible, but what we can do is make it annoying, by adding cryptographic signatures to the plugin dlls loaded by a game which are verified by NVGT. Anyone who is extremely worried about this will need to build NVGT from source with statically linked plugins.

### test cases
NVGT has a test runner with over 300 tests, but it is not hooked up to the CI yet. Doing so would let us instantly see if something goes wrong with the engine.
