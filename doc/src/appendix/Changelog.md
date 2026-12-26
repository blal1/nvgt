# Changelog
This document lists all major changes that have taken place in NVGT since we started keeping track.

## New in 0.90.0 (in development):
This section isn't a complete list of what changed since 0.89.1 yet. It begins with the changes that may require you to adapt a script.

### Changes that may affect existing scripts
* Scripting language:
    * An exception that isn't caught in a thread or in the processing callback of an audio engine is now reported and ends the program, where it was once silently ignored. The exit code after an uncaught exception is 70, in compiled programs as well.
    * When the program ends, threads that still run script code are stopped first. If one of them is stuck for more than a second, files are saved and the program ends without calling the remaining destructors.
    * Functions can call each other 100000 levels deep by default, so endless recursion results in an exception soon. The scripting.max_call_stack_size setting changes this.
    * The stack of a script is limited to 256 MB by default, which the scripting.max_stack_size setting changes.
    * Discarding or replacing a script_module that is running throws an exception. A ref can only hold handles to reference types.
    * Functions declared in scripts can no longer have variadic parameters (`void f(int ...)`), which crashed the compiler.
    * get_last_error_text is now a function of NVGT instead of bgt_compat.nvgt, so remove it from your script or your own copy of that include.
    * A script_module only has memory_allocate, memory_allocate_units, memory_reallocate and memory_free if its access mask includes NVGT_SUBSYSTEM_RAW_MEMORY, as untrusted code could corrupt memory with them.
    * An object can no longer be used in the expression that initializes it (`int[] a = a;`), which crashed.
    * An enum value that exists in several enums is now an error where nothing tells which one is meant, and so is a division of constants whose result is too large for the type.
    * Changing the size of an array or sorting it from within its own comparison function or a copy constructor throws an exception instead of corrupting memory.
    * Sorting an array keeps the order of equal elements, and places null handles first.
    * Programs that use the constant 0x8000000000000000 must be compiled again, as it was saved as 0.
* Audio:
    * tone_synth::write_wave_sound puts the sound into sound_default_mixer, as `sound()` does.
    * tone_synth starts with the sawtooth waveform, as in BGT.
    * sound_pool::set_sounds_amp takes a linear amplitude from 0 to 1, and paused sounds keep their slots in a pool.
    * In soundtrack.nvgt, `&` joins notes into a chord again.
    * The pause and stop methods of music_manager also affect a track that hasn't started yet.
    * The volume, pan, pitch, distances and similar properties of a sound with nothing loaded return the values of a new sound rather than NaN.
* User interface:
    * The buttons of alert, question, input_box and info_box are in the user's language on every system.
    * The shortcuts of audio_form and its commands such as control+a follow the keyboard layout of the user. In layouts that can't type a Latin letter, they stay at the position of a US keyboard. audioform_letter_key does the same for your own commands.
    * In the names of the buttons of message_box, an ampersand before a letter or digit now sets a shortcut, such as `&Yes` for alt+y on Windows, and isn't shown. Write `&&` for an ampersand, as in `R&&D`. "Save & quit" is shown as before.
    * On Windows, the buttons of message_box are arranged from left to right unless MESSAGE_BOX_BUTTONS_RIGHT_TO_LEFT is given, and the first one has the focus if there is no default button.
    * audio_form refuses a 51st control, disabled controls ignore the user, and set_disallowed_chars replaces the previous characters instead of adding to them.
    * reset_keyboard also releases simulated keys. tts_voice::set_voice returns false and keeps the previous voice if the new one can't be selected.
* Data:
    * serialize leaves out cycles and anything nested more than 127 levels deep, and deserialize rejects impossible sizes.
    * pack_file::extract_file and file_put_contents return false if the last part can't be written, for example because the disk is full.
    * deserialize throws an exception for data from a newer format, and leaves out arrays of types that can't be serialized. Enums and arrays of classes in a namespace are restored now.
    * file::open returns false for a name that the system doesn't allow instead of throwing an exception.
    * A missing or null JSON value is only equal to another one, no longer to 0 or an empty string.
    * Putting a json_object or json_array in itself, directly or through others, throws an exception. Such data was never freed and crashed when it was written. Writing data nested more than 500 levels deep also throws one, as does an indentation above 1000. Data nested up to 500 levels deep can also be read, where the limit was 128.
    * datetime::set and calendar::set throw an exception if the month isn't between 1 and 12.
    * natural_number_sort compares numbers of any length correctly, and ignores the case of letters in front of a number.
    * A var that is const can no longer be changed by assigning a json_object or json_array to it.
    * random with a range larger than 8388608 can return every number of it, so it returns other numbers for the same seed than before. Smaller ranges are unchanged.
    * string_aes_decrypt rejects invalid padding.
    * settings::remove_value saves at once.
    * database_object::commit returns false if the row was refused, for example because its primary key already exists.
    * The rfind and find_last methods of the text properties in db_props.nvgt start at the end by default.
* Network:
    * http follows redirects as the standard says: the request becomes a GET without a body after a 303, or after a 301 or 302 in response to a POST. A redirect that can't be followed safely is returned to the script.
    * url_encode always encodes a plus sign as %2B, and url_decode turns a plus sign into a space.
    * parse_email_message reads the recipients. If you add your own and send the message, it also goes to the original ones.
* World:
    * Physics shapes and characters with sizes that are not valid numbers, and dynamic bodies without a mass, throw an exception instead of making bodies whose position is not a number.
    * The search_range of the pathfinder is a limit per axis, and parent aware callbacks are asked about every step, so they are called more often.
    * get_3d_distance_circle with two vectors returns the sum of the axes like the version with numbers. The should_run callback of a character controller also applies while it is moving.
    * physics_world throws an exception if max_bodies isn't between 1 and 8388608, and planes are refused for characters and dynamic bodies.
    * On Windows, physics bodies turned in the opposite direction of their angular velocity. They now turn the right way, so remove any minus sign that a script used to make up for this.
    * physics_shape::local_bounds is always relative to the origin of the shape.
* Command line and compiling:
    * NVGT finds its includes, stubs and libraries when started through a symbolic link on Linux and macOS.
    * Compiled games that are started through a symbolic link on Linux and macOS find the files next to the real executable. Its directory is now also their working directory, so files that a game saves with relative paths are there instead of next to the link.
    * Error messages no longer contain paths of the computer that built NVGT.
    * Sounds, packs and other data that hardly gets smaller are stored uncompressed in Android packages, so that seeking in them is fast.
    * Compiling a script that uses a plugin for iOS is an error, as the game couldn't start.
    * Compiled games verify the libraries of their plugins before loading them, and refuse to start if one was replaced, damaged or is missing. Signing the libraries after compiling is fine, but compile again after any other change to them. Set build.verify_plugins to 0 to turn this off.
    * Errors about plugins in compiled console programs are printed instead of shown in a message box.
    * Errors and warnings are written to stderr rather than stdout, and `--silent` hides them too.
    * An asset from outside the folder of the script is stored under its own name, and a destination outside of the bundle is an error. The `$folder` form keeps its files uncompressed.
    * A period in the name of a product is kept, so `game 1.2.nvgt` no longer becomes `game 1.zip`.
* Text:
    * string::split with full set to false no longer skips short elements if there are 3 or more delimiter characters. With allow_blanks, the same delimiter twice in a row now has a blank element in between.
    * print and println show up to 15 digits of a double and 7 of a float instead of 6.
* network::get_peer_address no longer includes the port on Windows.
* legacy_sound: sound::pitch_lower_limit is 5 with a sound loaded, which is the lowest pitch that was ever accepted.

### Added
* Soft bodies for physics_world: nets, curtains, trampolines, ropes and balloons that characters and bodies can touch. See physics_world::create_soft_body and the Physics Tutorial.
* audio_encoder::write_failed, which tells that encoded audio couldn't be written, for example because the disk is full. get_last_error tells why.
* Bindings of the shared library for C#, Rust, Java and Go, with examples and tests, in library/bindings.
* Programs that use the shared library can offer functions to scripts that take parameters of any type and return references, and can run scripts with app_init, app_iterate, app_event and app_quit, also from their own loop.
* Programs that use the shared library can limit what a script may use with nvgt_engine_set_script_permissions, and their functions can find out which script has called them with nvgt_get_calling_script. The example processes.py runs each script in a process of its own.
* The release workflow builds and tests the shared library for Windows, Linux and macOS as a separate download, installs the packages for Debian, winget, Scoop and Homebrew to test them, and can publish an apt repository when started by hand.
* dialog_socket, which receives whole lines and status replies of text protocols such as SMTP, IRC and those of MUDs.
* Releases include a Debian package, and scripts make an apt repository and the files for winget, Scoop and Homebrew. See Packaging NVGT for Package Managers.
* Files bundled with #pragma asset can be used on Android with the same paths as elsewhere, including streaming, seeking, packs, find_files and chdir. This hasn't been tried on a device yet. The app.asset_directory option treats a directory like the assets of an Android package, to test this on a computer.
* touch_button_interface in touch_gestures.nvgt, a button on the screen that is held as long as a finger touches it.
* NVGT can be built as a shared library (nvgt.dll, libnvgt.so or libnvgt.dylib) with the CMake option NVGT_LIBRARY, so that programs in C, Python and other languages can run scripts, offer functions to them, and use objects, sounds, packs and speech. See Using NVGT from Other Languages.
* The bundler can sign applications for macOS and iOS, and have those for macOS notarized, if build.mac_signature_identity or build.ios_signature_identity is set.
* Applications for iOS contain a minimum version, a launch screen, the supported devices and a text about the microphone. The build.product_icon option sets the icon for macOS and iOS, and other options set the devices, the orientations and additional entries of Info.plist.
* Vehicles for physics_world, with wheels, suspension, an engine and a gearbox. Their engine speed, skidding and the material under each wheel can be used for sounds.
* Cone, pulley and six axis constraints for physics_world, and convex hull shapes, which are made from a set of points.
* The website offers the documentation of the last public version by default, and that of the development version at /docs/dev. Each page says which version it documents and links to the other one.
* The buttons of message boxes have shortcuts on macOS, with the command key, and on Linux, with alt. On Linux they are shown by zenity or kdialog, which Orca can read, if one of them is installed.
* Constraints for physics_world, which connect bodies as hinges, sliders, ropes and springs, or hold them together. They can have limits and motors, and break under a force of your choice.
* Mesh, height field and compound shapes for physics bodies. A physics_transform can also be assigned to another.
* generate_system_id, which identifies a computer or phone by the identifier of its system or manufacturer. Unlike generate_system_fingerprint, it tells phones of the same model apart and doesn't change when memory is added.
* script_module::reload, which replaces the code of a module while the game runs and keeps the values of its variables, including objects of classes that changed.
* script_type and script_object, which inspect classes, create objects, and use properties and methods by their names, along with script_get_type and script_module::get_type_by_name.
* get_last_error tells why most functions failed, with the codes of the last_error_code enum, and get_last_error_text describes the reason. http objects have error_code and error_text, and plugins can report errors with nvgt_set_last_error.
* script_module::set_permissions, which limits a module to chosen functions, classes, groups, plugins and imports.
* script_reload, which replaces the code of the running script and keeps the values of its global variables. SCRIPT_RELOAD_COUNT tells how often this has happened.
* serialize saves objects of classes that implement auto_serializable without an opCast, including private properties, shared references and cycles.
* The touch_gestures.nvgt include, which recognizes gestures made with several fingers, with an analog stick and explore by touch.
* The state_machine.nvgt include, for enemies, menus and anything else that is always in one of several states.
* The tween.nvgt include, which changes numbers and positions over time, with 20 easing functions.
* The save_game.nvgt include, with save slots that survive a power failure, detect damage and convert the data of older versions.
* The i18n.nvgt include, which translates games with plural forms, parameters and fallback languages.
* The behavior_tree.nvgt include, which builds the decisions of characters from conditions and actions.
* The task_scheduler.nvgt include, which delays, repeats, chains, waits for and cancels functions on the main thread.
* The network_sync.nvgt include, with remote procedure calls, objects that a server keeps up to date on its clients, and smooth movement between updates.
* What forms, menus and virtual dialogs say by themselves can be translated with form_text_translator, or tr_ui of i18n.nvgt.
* The adaptive_music.nvgt include, for music made of sections and layers that change with the game, always on a beat or bar.
* `dictionary::get` can take a default value.
* Enums of any size can be stored in a dictionary.
* force_key_down, force_key_up, reset_forced_key and reset_all_forced_keys, as in BGT.
* ed25519_sign and ed25519_verify, to prove that updates and other data come from you, and password_hash, password_verify and password_derive_key, which use Argon2id.
* `pack_file::create` has an argument for keys that are passwords, which makes guessing them slow.
* audio_compressor_node, a compressor and limiter with a sidechain, which can also lower music while somebody speaks.
* physics_world::set_sensor and is_sensor, for areas that report who enters and leaves them without being in the way.
* physics_world::cast_shape, get_overlapping_bodies and get_bodies_at, which find what is in the way of a shape or inside an area. cast_ray can now ignore a body, such as that of the player.
* audio_pitch_shift_node, which changes the pitch of audio without its speed, or, together with the pitch of a sound, the speed without the pitch.
* The motion_sensor class for the accelerometer and gyroscope of phones, and joystick::get_motion for those of gamepads.
* A `sound@` can be used where a `mixer@` is expected, and `cast<sound>()` converts it back.
* The callback property of joyboard, which keeps the game going while the player types.
* server_socket, which accepts TCP connections, and datagram_socket, which sends and receives UDP datagrams.
* http_server, which answers HTTP requests and accepts web sockets from the game loop.
* http_server and server_socket can encrypt their connections with TLS, using a tls_certificate that can be replaced while they run.
* stream_socket::start_tls, which encrypts a connection to a server.
* ssl_trust_certificate, which makes a certificate of your own known, so that ssl_verify_certificates can stay on for test servers.
* `stream_socket::receive_bytes(length)` works without giving the flags.
* string_encrypt_authenticated and string_decrypt_authenticated, which detect data that was changed.
* predelay, repeat_f and repeat_intro in music.nvgt.
* exponent, number_to_hex_string, list_sound_devices and bgt_weekday in bgt_compat.nvgt.
* Message boxes on Windows are those of the system: ctrl+c copies their text, and alert and question have buttons in the user's language.
* thread_queue, a queue with priorities to send values between threads.
* layered_configuration, settings from defaults, ini, properties, json and xml files and the command line.
* datagram_socket can join multicast groups, for example to find games on the local network.
* rotating_log.nvgt, for log files of a limited size that several threads can write to.
* Editors can debug scripts through the Debug Adapter Protocol with the option --dap, over stdin and stdout or a local port.
* extra/vscode contains an extension for Visual Studio Code that runs, debugs, checks and compiles scripts, completes names, and describes functions and their parameters. It tells the number of errors and the first one in a single notification, and never starts NVGT in a folder that isn't trusted.
* On Linux, tts_voice can list and select the voices of Speech Dispatcher and change their rate, pitch and volume. `speaking` and `speak_wait()` work there as well, and tts_voice connects again if Speech Dispatcher was restarted.
* audio_ui.nvgt, the recommended successor of form.nvgt. Its controls are objects with properties and callbacks, and it has tabs, groups, undo, dialogs on top of each other, custom controls, and replaceable speech and input. form.nvgt stays for existing scripts.
* get_key_character, which returns what a key types in the keyboard layout of the user. With command set to true, every Latin letter is on exactly one key.
* georadius_places and georadiusbymember_places in the redis plugin.
* The state and time of audio nodes, the device of audio_engine, the mixer of a mixer or sound, and the volume of microphone are usable as properties. The sender, subject and priority of mail_message and the file_type of ftp_client can be assigned.
* `nvgt -P script.nvgt` includes the plugins of that script in the as.predefined file.
* The manual has a cookbook with 21 guides, a page about signing and installing games for macOS and iOS, five more game projects, exercises with solutions, a guide to object oriented programming, a quick reference of the language, a glossary, frequently asked questions and an explanation of error messages. Five of the games are also in extra/samples, and a larger version of a sixth.
* The reference of the includes covers callbacks, base classes for your own behavior tree nodes, easing functions, plural rules and form_text.
* extra/samples has two more complete games that need no sound files: platformer, a side scroller with five levels, and harbor, an online world with its servers, client and test. The tests of the sample games are now part of NVGT's own tests.
* The reference documents every function, class and property of the engine and its includes with the signature it really has, and the licenses of all libraries that NVGT ships are listed.

### Fixed
* The following corrections for macOS, iOS, Android and Linux haven't been tried on real systems yet:
    * info_box on macOS and iOS shows read-only text with a Close button, instead of a field that can be edited.
    * Errors in the memory management of tts_voice and lost messages of VoiceOver on macOS and iOS.
    * The native handle of a game_window on macOS was always 0.
    * An application for macOS can be started from a terminal.
    * Sound and recording continue after a phone call or another interruption on iOS.
    * Games made with the SDK of iOS 27 can be resized like other applications.
    * On Android, find_files, find_directories and glob also list assets in the root and in directories that the game has written to.
    * On Android, dialogs label their text field for screen readers, close with the application instead of hanging, accept every character, and report with get_last_error that they were canceled or failed.
    * On Linux, input_box and info_box report an error if there is no display, and kdialog shows HTML as plain text.
    * On Linux, message boxes with more than two buttons return the right number for the third button and those after it when zenity shows them, and alert sets an error if there is no display.
    * On Linux, losing the connection to Speech Dispatcher can no longer close a file of the game or end it.
    * On Linux, the first text for the screen reader after Speech Dispatcher or Orca was restarted is no longer lost.
    * On Ubuntu 24.04, a game no longer freezes if Speech Dispatcher ends or is restarted while the game runs.
* The shared library: an engine that is created after another one was destroyed no longer keeps settings of the first, such as ssl_verify_certificates = false or the materials of physics, and no longer crashes if a script had used the profiler. Loading or releasing scripts while other threads call functions whose default arguments have to be compiled no longer fails or crashes.
* get_last_error also covers http_server, tls_certificate, tts_voice, screen readers, file dialogs, script_module, the functions that decode text, images, layered_configuration, the packs of legacy_sound, and the nvgt_curl, git2nvgt and redis plugins. After a file dialog, LAST_ERROR_CANCELED means that the user has canceled it.
* An uncaught exception or exit() in a thread now ends the program even while the main thread waits for something, including a lock or an atomic. Threads that wait for an atomic no longer keep the program from ending.
* An audio_encoder that writes to a memory_writer larger than the file no longer loses everything after the first write.
* PCM data with an odd number of bytes, such as 8 bit mono, is loaded with its full length instead of 0.
* The compiler's errors are no longer lost after a script_module was compiled or loaded, or after the e command of the debugger.
* async: an object that passes this to a handle or a reference is no longer copied, and copying that would never end is an exception instead of a crash.
* script_module: set_bytecode refuses what a mask chosen with set_access_mask doesn't allow. What a plugin registers without choosing a subsystem needs NVGT_SUBSYSTEM_UNCLASSIFIED in such a mask, while modules without a chosen mask can use it as before.
* nvgt_curl no longer crashes if debug_file can't be opened.
* An audio_encoder can no longer be opened with more channels than NVGT supports, which could take all memory, and the program no longer hangs if the conversion of the sound can't be prepared.
* touch.nvgt: keys stayed pressed if interfaces changed during a gesture and after compound swipes, and a callback that removed interfaces caused an exception. Flicks and compound swipes can also be mapped for more than one finger.
* The bundler could wait forever for a tool that printed a lot.
* The half_height of a capsule shape created with a half height of 0 was wrong.
* timespan(seconds, microseconds) could read negative numbers wrongly on Linux and macOS.
* generate_system_fingerprint and generate_system_fingerprint_legacy1 could crash on a Mac without a readable serial number. Their code was rewritten, and their results are the same as before.
* Bundling:
    * Compiling could delete or replace the original files of assets, for example those of `#pragma asset "../sounds"`, or files in linked folders.
    * The path of `#pragma embed` starts at the directory of the main script, so compiling from another directory finds the pack.
    * Packages can be created in folders whose names contain any character.
* Scripting language:
    * Memory errors and crashes in array, grid and any with enums of other sizes than 32 bits, or when the code they call changes them. Sorting and inserting is also much faster.
    * Crashes and wrong results of the compiler with 64 bit enums, and with an exception in the constructor of a class.
    * Very deep recursion no longer takes seconds.
    * An object that is created in a try block is always destroyed when an exception is caught. It was forgotten if an earlier block of the function had used the same place in memory, so a mutex_lock could keep its mutex locked forever.
    * Arrays, dictionaries, any, grid and ref survive scripts that change or destroy them while they are used, and an iterator of a dictionary that is no longer valid throws an exception.
    * Errors in includes and pragmas name the file and line that contains them.
    * The debugger shows enums that are negative or smaller than 32 bits correctly.
    * exit works while global variables are initialized, and sleep waits in functions that run in a thread.
    * Programs could crash while they ended if threads were still running, or when exit was called from a thread. Each thread now has its own last_exception_call_stack.
* Networking: on encrypted stream_socket and web_socket objects, poll notices data that is already decrypted, and stream_socket::receive_bytes with a timeout or without arguments decrypts what it returns.
* Audio:
    * sound_environment doesn't play the reverb of older sounds again when a sound starts during or after its tail, and sounds after a pause no longer lack reverb until the next simulation.
    * Sounds that were stopped or sought no longer begin with up to 512 frames of audio from their old position, about 11 milliseconds, when they were played again.
    * Loads that failed could be reported as successful, and opening and closing files on several threads could wait forever.
    * An audio_engine that is no longer used is destroyed, along with its device and threads. Its processing callback can be replaced at any time.
    * Files larger than 256 KiB that are streamed from a URL can loop.
    * On a computer without any output device, the first use of the sound system threw an exception and the next ones could crash. Games now run in silence there.
* Network:
    * mail_message returns the text of its content, keeps all parts when it is parsed, can be sent several times, and encodes names and subjects that aren't plain English text. Line breaks in them can't add headers.
    * mail_message also encodes the names of attachments and other headers that aren't plain English text. smtp_client greets the server with the name of the computer, and SMTP_AUTH_LOGIN works with servers that ask for the username in their own words, where it once reported success without logging in.
    * blocking_redis_subscriber no longer crashes once it is connected, doesn't miss the first message, stays connected while no messages arrive, and stops if the connection is lost. The answer of exec() in redis_client is nil if a watched key has changed.
    * http sends the port in the Host header, reuses the connection if keepalive is on, and doesn't try again after a certificate was rejected.
    * Git commits, iterators and entries remain usable after their repository is closed.
* World:
    * coordinate_map finds areas with any negative priority and rotated areas everywhere, no longer releases an area twice, and its filters may reset the map.
    * Many crashes of the physics engine with missing, removed and static bodies, characters and large worlds.
* Data:
    * A sqlite_pack that another program has locked reports an error after 5 seconds instead of waiting forever, and its key can be changed.
    * A single asterisk opens the first pack embedded with `#pragma embed`.
    * Fonts are found by family or full name, also within collections.
    * A datastream can be closed before the ones that are connected to it, and a stream can't be connected to itself in a circle.
    * regexp_replace no longer runs forever with a pattern that matches an empty text.
    * format_float no longer ends the program with huge numbers.
    * A timer_queue survives callbacks that change or destroy it.
* User interface: renderers, textures, fonts and the menus of tray icons can still be used without a crash after their window or icon is gone.
* input_box and info_box on Windows were written again, without the code they contained that came from an article under another license. They are now standard dialogs, info_box also accepts lines separated with \n alone, and an input of just "ÿ" is no longer taken for a canceled dialog.
* array::find is much faster with strings, above all while large dictionaries exist.
* The channels of soundtrack.nvgt stay together at every tempo, music_manager::upcoming_filename no longer returns the track that is fading out, and forms of input_forms.nvgt say why a character is refused.
* On Linux, plugins that need another library, such as git2nvgt and legacy_sound, find it in the lib folder next to them, and the error shown when a plugin can't be loaded names the library that is missing.
* On macOS, programs started with PROCESS_BACKGROUND had no process ID, so waiting for one never ended, and killing one ended the game itself.
* legacy_sound no longer crashes with sound environments, several mixers or damaged packs.
* The Windows installer only installs the plugins that were selected, and its context menu works if NVGT is in a folder with spaces. It can download the documentation for a new installation, and uninstalling keeps files of your own in the folder of NVGT.
* SOUNDSYSTEM_LAST_ERROR is no longer replaced with success by the audio that plays in the background.

## New in 0.89.1-beta (10/09/2024):
* Fixes copying of shared libraries while bundling on MacOS which was resulting in an assertion violation from Poco.
* Fixes MacOS not changing to the directory of scripts launched from finder or the open command.
* Hopefully we've finally resolved all of the MacOS includes resolution issues, there should be no more manually adding include paths to your scripts or command line invocations!
* Fixes the enter key not pressing the default button in audio form lists.
* Linux cross compilation should work again, the Linux build script was pulling down the wrong version of Angelscript.
* `#pragma platform` has been deprecated, you should use the command line / menu options / UI to specify platforms instead.
* Adds preprocessor macros to check platform! You can surround code in `#if android ... #endif` for example, or `#if_not windows ... #endif` as well. You can even use this to specify custom includes or pragmas just on certain platforms.

## New in 0.89.0-alpha (10/09/2024):
* NVGT has now switched to using InnoSetup for it's installer, adding several new options such as adding to path, start menu icons etc.
* Added the script_function::get_namespace() method as well as script_function::retrieve() which takes a native function handle derived from a funcdef.
* Including pack files via the `#include` directive has been removed in favor of being able to include scripts of any extension, you should use the `#pragma embed` directive to do this instead.
* NVGT games now run on intel as well as arm mac computers!
* The calendar object is now registered as a reference type with Angelscript meaning it now supports handles, for BGT backwards compatibility. The other datetime classes are still value types.
* Added bool sdl_set_hint(const string&in hint, const string&in value, sdl_hint_priority priority = SDL_HINT_NORMAL) and string sdl_get_hint() functions, allowing the user to customize over 200 different SDL options from screen orientation to the video backend used and many more.
* Adds atomic types, or in other words more concurrency primitives.
* The array class can now work with negative indicies to access elements starting at the end of arrays, For example `array[-1]` now returns the last element in the array.
* Registered SYSTEM_PERFORMANCE_COUNTER and SYSTEM_PERFORMANCE_FREQUENCY properties as well as nanosleep and nanoticks functions, still needs documentation.
* ini.nvgt include is now free of bgt_compat! Added quick test for it.
* Fixed a bug in instance.nvgt include regarding automatic mutex name generation.
* The compiler now includes a status window that continues getting updated with messages reporting what is currently happening during compilation.
* Adds refresh_window() function, allowing manual pulling for windows events encase you want to use your own sleeping methods.
* Adds input_forms.nvgt include with functions to quickly retrieve information using an audio form, test/example in test/interact/test_input_forms.nvgt.
* Introduce new menu system based on audio form, in menu.nvgt. As a result, the old dynamic menu has been renamed to bgt_dynamic_menu.nvgt to make it clear what one is legacy.
* Registered some new vector functions such as cross, length2, distance and distance2 etc.
* datastream.available is now an uint64 rather than int.
* The ghost settings object in bgt_compat.nvgt was removed, as a new settings.nvgt include was contributed to the project! While the new settings object does not currently support the windows registry, this is made up for by several useful features such as encryption, data format selection, default values and more. You can read the top of settings.nvgt for a full list of changes. The new settings.nvgt script is `#included` by default in bgt_compat to avoid any compatibility issues.
* Though this effort is still somewhat on going, most parameters of NVGT's builtin functions and methods have been properly named. Not only does this mean that passing named arguments works, but it is also a small step closer to a VSCode or similar plugin.
* screen_reader_output/speak now have their interrupt booleans set to true by default.
* Though a more advanced (multi-selection / non-blocking) API for this will be added in the future, simple open_file_dialog, save_file_dialog, and select_folder_dialog functions have now been added.
* There are now 2 new functions which have yet to be documented, bool simulate_key_down(uint key) and bool simulate_key_up(uint key). These directly post SDL keydown/up events to the event queue.
* Any key_up events with matching keycodes as any key_down event in the same frame will now be moved to the next frame. This previously only happened with a few specialized events (namely voice over arrow keys and windows clipboard history), but now this is done in all scenarios meaning that the Mac touch bar and other on screen or touch based keyboards should now function properly.
* adds is_console_available function.
* Fixed a serious bug in pack::add_memory that caused adding large files to usually fail.
* Adds the `string generate_custom_token(int token_length, string characters);` function to token_gen.nvgt include.
* Add virtual_dialogs.nvgt include.
* Add datastream.sync_rw_cursors property (true by default).
* tts_dump_config and tts_load_config in speech.nvgt include can now save screen reader usage setting.
* ADDED ANDROID PLATFORM SUPPORT, NVGT RUNS ON MOBILE! This includes gesture detection (touch.nvgt include or query_touch_device function), screen reader speech through Android's accessibility event API, and android TextToSpeech engine support through  the tts_voice class! The support is still young and there are many improvements still to be made (only the default tts voice can be used right now and the only way to embed sounds is by using the `#pragma embed pack.dat` feature for example), but even running small nvgt scripts from source is possible at this point with NVGT's Android runner application, and one-click APK bundling is possible!
* NVGT now has a bundling facility! It can create .apk packages for android (assuming the needed android tools are available), it can create MacOS app bundles on all platforms though only a .dmg on Mac (.app.zip on other platforms), and it can copy Windows/Linux libraries into place as well as bundle your asset files like sounds, readme and changelog all to create a fully distributable package in one click! It can even run custom prebuild and postbuild shell commands in case the bundling facility isn't quite doing enough for your needs. More information is in the compiling for distribution document. This means as an aside that NVGT's compiler application is significantly larger, as it must include the MacOS and Linux libraries on windows, the Windows and Linux libraries on Mac etc for the purposes of creating a fully functional app bundle no matter what platform it is compiled on.
* The compile script submenu has changed, it now contains options to compile for all platforms you have stubs for!
* Trying to embed a pack that doesn't exist no longer makes NVGTW.exe silently exit.
* Added the is_window_hidden function.
* NVGT's UI application now has a launcher dialog instead of informing the user that no input file was provided. You can run scripts, compile scripts including platform selection, or do a few other things such as viewing the command line arguments/version information.
* The directory_delete function now includes a recursive boolean argument.
* Upgrades NVGT to SDL3!
* Switched to UniversalSpeech static, no more Tolk.dll required for screen reader output!
* form.nvgt modifications:
    * The `form::is_disallowed_char` method will now always return true if the character is not allowed. This also automatically checks whether the control index is being used as either blacklist or whitelist, the `use_only_disallowed_characters` parameter.
    * Pasting text will now fail if the clipboard contains disallowed characters.
    * Fixes a bug regarding the go to line dialog and the column being set 1 character to the left from where it should be.
    * Adds the ability to create custom control type labels.
    * Added Link control type.
    * If you alt tab to the application from another program while in an audio form, it reannounces the current focus control.
    * Added Floating points support in sliders and Fixed home/end bug with sliders.
    * Adds set_list_properties method.
    * Added word deletion.
    * You can now serialize the `audioform_keyboard_echo` property.
    * Once an input field is popped out, You can use the F2 key to change between echo modes. The changed echo mode will be spoken out loud, as well as updating the `audioform_keyboard_echo` property.
    * The `reset` method now takes a new parameter, true by default, which resets the form's echo mode to default. This is useful to retrieve the value of the `audioform_keyboard_echo` property.
    * The go to line functionality can now be used on non multiline input fields as well. In non multiline fields, the line number field will be invisible.
    * Added a new method that allows you to toggle the go to line functionality. `bool set_enable_go_to_index(int control_index, bool enabled);`
* Added a new parameter in sound_pool's `update_listener_3d` function called `refresh_y_is_elevation` (bool) which toggles whether the sound pool should refresh the global `sound_pool_default_y_is_elevation` property. This makes it possible to constantly change the global property for the sound elevation.
* token_gen.nvgt can now generate different token types, see the `token_gen_flag` enum.
* Add string::is_whitespace method.
* Fix small memory leak in pathfinder due to not releasing callback data reference on path calculation failure.
* Add SCRIPT_BUILD_TIME property.
* Fixes missing const qualifier in mixer::set_fx which was causing random memory corruption on some systems and in some situations.
* Slightly improves include path resolution when running nvgt scripts on Macos.
* Speed improvements to find_files and find_directories especially on windows.
* Datastreams can now be implicitly created from strings.
* Add var::opCmp method.
* Documentation:
    * Updates compiling for distribution tutorial to talk about bundling facility.
    * Talk about Angelscript addons and delayed dll loading in plugin creation tutorial.
    * Documents TIMEZONE_* properties and refresh_window() function, update wait.nvgt to indicate that it calls refresh_window().
    * Document settings.nvgt include.
    * Document the number_speaker.nvgt include.
    * Partially document timestamp class, still needs operators and maybe a couple other things.
    * Completely documented thread_event class as well as concurrency enums.
    * update datetime property examples to say "set thing" instead of "current thing," document julian_day property.
    * Documents timestamp_from_UTC_time function.
    * Documents thread_current_id and thread_yield.
    * documents sound_global_pack property.
    * Various minor polishing for a few functions in data manipulation, audio, and user interface.
    * documented set_application_name, focus_window, is_window_hidden, and get_window_text. Also removed joystick_count from the documentation as it was an old SDL2 function.
    * Update pack documentation to note a confusion with get_file_offset vs. offset parameter as well as fixing inconsistent parameter name in read_file.
    * Added many more docs for the pack object, documented file_copy function.
    * Updates toolkit configuration tutorial to include all new options.
    * Added a note in the introduction topic that indicates the incomplete state of the docs.
    * Update contributors.
    * Array: `insert_at`, `remove_at`, most other methods with their examples.
    * dictionary, almost everything accept the indexing operator.
    * Environment global properties: `PLATFORM`, `PLATFORM_DISPLAY_NAME`, `PLATFORM_VERSION`, `system_node_name`, and `system_node_id`.
    * file datastream, including write method in the datastream documentation.
    * Token Gen documentation updated, including its enum constants.
    * Adds a not yet complete memory management tutorial.
    * Todo updated.
    * Fixed return type of network::connect and resolve syntax error in tts_voice constructor reference, other various syntax and formatting.
    * Audio game development tutorial has been slightly updated.
    * audio_form documentation is now mostly complete.

## New in 0.88.0-beta (07/01/2024):
* several improvements to the audio form:
    * fix the go to line dialog, it had broken a few versions ago when converting the form to no longer need bgt_compat.
    * adds method `bool is_disallowed_char(int control_index, string char, bool search_all=true);` which checks whether the given characters are allowed. It is also possible to make the search_all parameter to true or false to toggle whether the method should search to match full text, or every character. You can also omit the control_index parameter, in which case the method is used internally in the control class.
    * adds method `bool set_disallowed_chars(int control_index, string chars, bool use_only_disallowed_chars=false, string char_disallowed_description="");` which sets the disallowed characters in a given control. Setting the use_only_disallowed_chars parameter to true will restrict to use only characters that have been set into this list. The char_disallowed_description parameter is also optional and sets the description or the text to speak when the user types the character that isn't allowed. Default is set to empty, meaning there will be silent when the user types the not allowed character. Setting the chars parameter to empty string will clear the list, thus setting to its original state.
    * Adds methods is_list_item_checked and get_checked_list_items, also made the get_list_selections function return a handle to the array.
    * Add a type of list called tab panel. This does not include the ability to assign controls to each tab automatically right now, but instead just the facility to create a list that acts more like a tab control.
* adds blocking functions to and exposes the pause functionality in the music manager include.
* adds a boolean to sound.play (true by default) which controls whether to reset the loop state on sound resume, so it's now possible to pause a looping sound and resume it without knowing whether the sound loops.
* add functions to var type such as is_integer, is_boolean, is_string and more to determine what is stored in the var, also var.clear().
* Added `sound_pool_default_y_elevation` property into sound_pool. This property will be useful to set default `y_is_elevation` property of each sound pool without having to change later for every sound pool you declare. Note, however, that it will only work for sound_pools declared after the variable is set, for example a global sound_pool variable will likely initialize before any function in your code could set the property.
* improve passing arguments to async calls.
* Fix critical bug if using network_event by handle that could allow the static none event to get value assigned to! Also better type info caching during the creation of some arrays.
* improve the speed of stream::read() when the stream size can be determined, which can be done automatically for files.
* users should no longer need to install libgit2 and openssl in order to run NVGT games on MacOS!
* Implement the recently contributed AVTTSVoice class into nvgt's tts_voice object, meaning we now have AVSpeechSynthesizer support for MacOS in NVGT! Temporary caveats:
    * Though this works well enough for people to start playing with, it still needs more testing. In particular, too much switching of voices followed by speech could cause a tts_voice object to break, calling refresh would probably fix it. Exact condition to reproduce unknown.
    * We also still need to figure out how to clamp the MacOS rate/pitch/volume parameters into the -10 to +10 that is typically used in the tts_voice class, so parameter adjustment may be rough for a short time.
    * The contributed class provides methods to handle languages, but the nvgt tts_voice class does not yet have these, as such voices just have raw names for now until we brainstorm more API.
    * For now this class speaks using the operating system directly and does not interact with bass, and so speak_to_memory is not yet supported. This will be addressed as the AVSpeech API does give us methods to do this.
* It is now possible to open .nvgt scripts directly within finder with the MacOS app bundle!
* array.insert_last can now take a handle to another array.
* Documentation:
    * major spell checking session as well as some formatting.
    * array::insert_last method.
    * sound::loaded_filename method.
    * string::format method.
    * get_characters function
    * idle_ticks function.
    * mutex class
    * concurrency article
    * Game programming tutorial updates
    * Clarifies some information in the distrobution topic.
    * Include direct links to MacOS and Linux build scripts.
    * Minor updates to contributors topic.
    * Updates to the todo and bgt upgrading topics.

## New in 0.87.2-beta (06/17/2024):
* Hopefully removed the need for the user to run `xattr -c` on the mac app bundle!
* Fix an accidental UTF8 conversion issue introduced into screen reader speech that took place when implementing speech dispatcher.
* NVGT will no longer fail if a plugin pragma with the same plugin name gets encountered multiple times.
* Fix minor error in bgt_compat's set_sound_storage function where the filename stored was not caching for display properly.
* Improve the downloads page to include release dates and headings for old versions as well as file sizes, yes we do still intend to integrate with github releases.
* Fix the broken SCREEN_READER_AVAILABLE property on windows.
* New documentation on compiling a game for distribution.

## New in 0.87.1-beta (06/16/2024):
* This patches an issue with the speech dispatcher support on linux where calling screen_reader_unload() would cause a segmentation fault if it had not loaded to begin with due to no libspeechd being available.
* Fixed a severe lack of debugging information issue where if a plugin could not load on linux, no error information was printed and instead the app silently exited.
* Fix an issue where some error messages that printed to stdout were not following up with a new line.
* Another enhancement to the network object which avoids an extra memory allocation every time a network_event of type event_none was created.

## New in 0.87.0-beta (06/16/2024):
* The jaws keyhook works even better than it did before and is nearing full functionality, though you may still need to alt+tab a few times in and out of the game window if JAWS restarts.
* Various improvements to the network object:
    * added packet_compression boolean which allows the user to toggle enet's builtin packet compressor allowing nvgt network objects to be backwards compatible with BGT if this is enabled!
    * Added packets_received and packets_sent properties.
    * network.destroy takes an optional boolean argument (flush = true) which can make sure any remaining packets are dispatched before the host is destroyed.
    * bytes_received and bytes_sent properties no longer wrap around after 4gb due to enet tracking that information using 32 bit integers.
* Add support for speech dispatcher on Linux and other BSD systems!
* You can now use the directive `#pragma embed packname.dat` as an alternative to `#including` your pack files.
* Fix broken quoted strings when handling pragma directives, resolving issues with the `#pragma include` option.
* Mostly finishes making it possible to configure various Angelscript engine properties as well as other NVGT options using configuration files, just needs polishing.
* bgt_compat's string_to_number function now trims whitespace to comply with bgt's standard, our new faster parse_float doesn't do that anymore in the name of performance.
* Fix issues with sound::push_memory():
    * actual audio files can be pushed to the function without modifying any other arguments other than the data string.
    * Calling sound.load() with a blank filename is no longer required before push_memory functions.
* Some polishing to the Angelscript integration:
    * If a global variable fails to initialize, the exception that caused it is now properly shown in the compilation error dialog.
    * There should hopefully be no more cases where a compilation error dialog can show up after a script executes successfully and throws an exception. Instead if the user enables the warnings display, they should properly see warnings before the script executes.
    * Set up the infrastructure to be able to store a bit of extra encrypted information along side the bytecode payload in compiled programs, for now using that to more securely store the list of enabled plugins as well as the serialized Angelscript properties.
    * Scripts no longer compile if they do not contain a valid entry point.
* Updated to the latest Angelscript WIP code which resolves a bytecode load error that had been reported.
* Revert the code changes to mixer::set_fx back to NVGT's first public release as the refactor did not go well and continued introducing unwanted side effects.
* Fixed bugs in find_directories and find_files on Unix platforms, the functions should now behave like on windows.
* Adds idle_ticks() function (works on windows and MacOS at present) which returns the number of milliseconds since the user has been idle.
* Update Angelscript's script builder addon which makes it possible to use unicode characters in script include paths.
* Add multiplication operators to strings, for example `string result = "hello" * 10;`
* There is a new way to list files and directories, a function called glob. Not only can it return all files and directories in one call, but you can even provide wildcards that enter sub directories. The function is documented in the reference.
* New additional version of json_array and json_object.stringify() which takes a datastream argument to write to.
* json_array and json_object now have get_array and get_object methods that directly return casted json_array@ or json_object@ handles.
* Added default_interrupt property in the high level Speech.nvgt include to set default interrupting for all the speech.
* Documentation: configuration tutorial, much of tts_voice object and other minor improvements.

## New in 0.86.0-beta (06/08/2024):
* running nvgtw.exe or the mac app should now show a message box at least rather than silently exiting.
* Improves the functionality of the JAWS keyhook. We likely still have more to go before it's perfect, but it is at least far better than it was before.
* pack::open is now set to read mode by default and will try closing any opened pack rather than returning false in that case.
* Added sound.loaded_filename property to determine the currently loaded filename of a sound object.
* Added string.reserve() function.
* Added  get_window_os_handle() function.
* Fix issues in sound::set_fx in regards to effect deletion.
* NVGT's datetime facilities now wrap Poco's implementations. Documentation is not complete, but the 4 new classes are datetime, timestamp, timespan, and calendar (which wraps LocalDateTime) in Poco and is called calendar for bgt backwards compatibility. Global functions include parse_datetime, datetime_is_leap_year and more, and all classes include a format method to convert the objects into strings given a format specifier.
* Converted most filesystem functions to wrap Poco's implementations.
* Fix potential issue with network where packets don't destroy on send failure.
* Added string_create_from_pointer to library functions.
* Though the sound pool will soon be superseded by better methods of handling sounds, it has received various improvements nevertheless:
    * Add y_is_elevation property. When this is set to false, the positioning works as normal, E.G. x is left/right, y is back/forward, and Z is up/down. When it's set to true, y is now up/down and Z is back/forward. This is useful for 2D platforming games for example, or games where y is up/down and Z is back/forward rather than the reverse. At some point this will be built into the engine so that it can be used on sound objects directly.
    * Fix a bug when using the new sound_default_pack global property.
    * Cleaned up the constructors and play_extended functions a bit.
    * bgt_compat.nvgt is no longer required to used this include.
* Adds a new function to dynamic_menu (add_multiple_items) that accepts an array of arrays. Each subarray must have at least 1 element. The first element is the text, the second element is the name. (#31)
* Fix a couple of issues in the url_post implementation.
* Register the Angelscript math complex addon.
* fix missing include of bgt_compat in dynamic_menu.nvgt
* fix number_to_words implementation appending null character to the end of it's output string
* Adds a set_sound_storage function to bgt_compat.nvgt which takes advantage of the new sound_default_pack property.
* Still a long long ways to go, but minor docs updates and a couple of new test cases.

## New in 0.85.1-beta (06/03/2024):
* The restart method on timers will now unpause them.
* Dramatically increase the speed of floating point string parsing.
* The form and speech includes no longer require  bgt_compat!
* adds sound_default_pack property.
    * For example, you can now create a pack object, execute the expression @sound_default_pack = my_pack; and from that point all sounds in the engine will use the default pack you have set unless you explicitly override it.
* Modified number conversion in sound mixer classes to use more efficient string -> number handling
* Fixed typo in doc for BSL license
* Start on the documentation for the pack object
* include form.nvgt in the speech.nvgt include by default.
* Add includes/number_speaker.nvgt (a port of bgt's class); makes it very easy to self-voice numbers!
* There are now a few more test cases as well as the beginnings of a benchmarking framework which will begin leading to several speed improvements such as the floating point processor mentioned above!

## New as of 05/31/2024:
* complete rewrite of NVGT entry point to use a Poco application. This includes much cleanup and organization and adds several features:
    * There is now proper command line parsing, help printing, config file loading for when we want to use it, and more.
    * This also introduces the change that on windows, there is now nvgt.exe and nvgtw.exe that gets built, one with the windows subsystem and one without.
    * Script files and nvgt's binary will check for config files with the basename of file + .ini, .properties, or .json.
* The above changes mean that we now implement the Angelscript debugger since the nvgt compiler is now always available in console mode.
* NVGT now uses symantic versioning, for example 0.85.0.
* Fixed script return code.
* NVGT finally has a cross-platform installer (NSIS on Windows and a .dmg file on macOS).
* The timer class once present in `bgt_compat.nvgt` is finally in the core of the engine!
* it is now possible to embed packs into executables! 
* The way Windows binaries load has been changed, meaning that UPX or any other binary compressor that supports overlays can now be used on your compiled NVGT binaries!
* The timer resolution should be much more accurate on Windows.
* Added a new, optional `uint timeout` parameter to the `network.request()` method.
* Improved documentation.

## New as of 05/25/2024:
* Wrapped `thread_pool` and `thread_event` from Poco.
* New function: `script_engine_dump_configuration()`.
* We now have an ftp_client class.
* raw memory allocation functions and memory_reader/writer datastreams to use them.
* May need more testing, but added the `async` class, for easily running a function on a thread and getting its return value.
* Many more docs.

## New as of 05/08/2024:
* Added a plugin to send notifications to systemd on Linux.
* Many more docs.
* `string.split()` should now reserve memory properly.
* Wrapped Poco for HTTP/HTTPS requests.
* Fix ancient bugs in soundsystem including too many functions registered as const and `close()` returning true on no-op.

## New as of 04/18/2024:
* The var type now has PostEnc and PostDec operators.
* UTF8 fixes: sound.load, and compiled applications can now execute if they contain non-english characters in their filenames.
* All code that I wish to share has been forked into what will hopefully be nvgt's long-standing repository which will eventually have it's privacy status switched to public!
* NVGT now has a build system! I know it's not the fastest one around, but needing a  middle ground between learning even more new things and using what I already know, I chose SCons purely because of the familiar pythonic environment and not needing to learn yet another new set of syntax rules. I'm just glad we're no longer building the engine using a series of shell scripts!
* Added basic steam audio reverb integration! It needs a lot of work and is far from being production ready (seriously this could slow your game to a crawl until I'm done with this), but nevertheless it is still around for testing!

## New leading up to 02/20/2024:
* NVGT now finally has a documentation structure!
* Unifying the file object into stream classes.

## New as of 01/06/2024:
* Misc sound system improvements (including the ability to set the pitch of a sound as low as 5).
* Fix memory leak.
* Remove sound_environment class for now.
* Should load bassflac.dll and bassopus.dll if present
* JSON Support.
* Better multithreading support with more primitives.
* More functions in the string class.
* New methods of operating system detection.
* Instance class removed from engine and replaced with include/instance.nvgt which wraps a named_mutex.
* Regular expressions now use PCRE2 via poco including lower level regexp class.
* Alert and question now use SDL message boxes (not sure what I think of this).
* Other misc changes.

## Note for changes before 01/06/2024:
Changes were roughly untracked before this time, but there is a rather large list of somewhat sorted changes below as committed to nvgt_bin (a repository where the NVGT testers could access and test NVGT). These are sorted by month where possible to make them easier to sort, but keep in mind that commits to nvgt_bin usually occurred all at once so that building NVGT was easier for all platforms. As such, expect these lists (while somewhat sorted) to become rather large! Additionally, some of these changes may be ambiguous due to being based off of nvgt_bin's commit messages only. At this time, it was assumed anyone using this engine had direct contact with Sam to ask questions.

## New as of 12/10/2023:
* Using more poco libraries including basic json implementation.
* Improvements to the sound crash.
* Fixes instances where the engine was not handling UTF8 properly.
* Performance increases such as updated hashmap and making network object faster.
* First and probably unstable implementation of a plugin system.
* Attempts to improve 3d pathfinding.
* Example of subscripting.
* More misc changes.

## New as of 07/24/2023:
* Switch to sdl2 for keyboard/windowing (new key_repeating / get_preferred_locales() / urlopen() functions as a result).
* Switch random number generators (see random_* classes).
* Fixed random_get/set_state().
* Now using Poco c++ libraries for various encode/decode/hash operations as well as better TIMEZONE_* properties and more (thus dropped cppcodec).
* UTF8 support.
* Multithreading support including mutex class.
* Library object.
* Basic msgpack support (see packet and string.unpacket functions).
* md5/sha1/sha224/sha384 hashing added as well as HOTP function (see TOTP.nvgt example).
* libgit2 support.
* Bytecode compression (#pragma bytecode_compression 0-9).
* Multiple windows stubs including Enigma Virtual Box.
* Reduced sound crashes
* Resolved a tts_voice crash.
* More misc.

## New as of 04/24/2023:
* Improvements to db_props include.
* New system information functions for custom system fingerprint or error tracking.
* Improvements to coordinate_map.
* Subscripting can now compile to bytecode.
* Fixed vector division scaling operators.
* Improved reliability of timer queue.
* Many more minor bugfixes.

## New as of 02/22/2023:
* Fixes major rotation issue
* Sqlite has more functions.
* db_props updated.
* Minor readme updates.
* scriptstuff reference issue fixes.
* Pathfinder micro speed improvement.
* file_hard_link and file_hard_link_count.
* More.

## New as of 01/17/2023:
* Sans speech and windowing, NVGT runs on Linux!
* Updated Bass/SteamAudio.
* SQLite3 wrapper.
* Improvements to subscript execution.

## New as of 10/21/2022:
* Script_module and script_function classes.
* Reduced sound crash.
* speed improvements and more.

## New as of 09/20/2022:
* Updated sound docs.
* Added sound_default_mixer property.

## New as of 09/09/2022:
* If you call the wait() function with long duration, the window no longer hangs.
* Fix string_hash() issue.
* Updated some BGT to NVGT gotchas.

## New as of 09/08/2022:
* Fixes string_split().

## New as of 09/07/2022:
* Upgrades SteamAudio to 4.11.
* Reduces sound crash.

## New as of 09/02/2022:
* Fixed bug in crypto.
* Sound crash now much more rare.
* String coordinate_map_area::type replaced with any@ coordinate_map_area::primary_data.
* Other misc.

## New as of 08/20/2022:
* print() function should now be lowercase again.
* Many very minor fixes and improvements.

## New as of 07/01/2022:
* Partially recoded pack streaming system to hopefully reduce sound crashes.
* Various random speed improvements and fixes.

## New as of 06/30/2022:
* Fixes a few speed issues with includes.
* adds ini.list_wildcard_sections().

## New as of 06/02/2022:
* Mostly works on making sound/pack more threadsafe.
* Make ini loading robust.
* Documents thread lock functions.

## New as of 05/26/2022:
* Documentation and test for include/music.nvgt.
* Updated readme a bit.
* Working on sound callbacks.
* Enabled bass_asyncfile for faster sound playback.

## New as of 05/22/2022:
* Updated INI.

## New as of 05/21/2022:
* sound.set_length() for streaming sounds.

## New as of 05/15/2022:
* Fixed run function regarding filenames with spaces.
* FTP uploads.
* MLSD directory listings with internet_request.

## New as of 05/08/2022:
* Bullet3 vectors.
* size_to_string updates.
* Other misc.

## New as of 04/26/2022:
* Sound preloading.
* byteshift encryption.
* timer_queue.exists and timer_queue.is_repeating.
* Minor speed improvements.

