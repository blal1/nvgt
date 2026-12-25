# To do list
NVGT is still a relatively young project with many areas that need improvement, and there are also several long-term goals for this project that are not yet realized. This document attempts to keep track of any intended development activity that has not yet taken place, both for existing NVGT developers and for anyone looking to find a way to help contribute to the engine. When you finish an item, please remove it from this list.

## User facing items
Items in this section generally affect end-users in some way and are not related directly to the codebase. Items may include classes we intend to add to the engine or areas of the website we wish to improve.

### VSCode extension
The extension in extra/vscode needs to be tried with screen readers, and could then be published in the Marketplace.

### Message boxes outside of Windows
The dialogs of macOS, IOS, Linux and Android need a test on real systems with VoiceOver, Orca and TalkBack. On macOS and IOS, `info_box()` shows an editable single-line field with OK and Cancel instead of read-only text with a close button.

### Physics additions
* Soft bodies are not available. They would add at least 36 KB to the executable, and have little use without graphics.

### get_last_error()
Most functions report why they failed through `get_last_error()` and `get_last_error_text()`. Still missing are `http_server` and `server_socket`, Speech Dispatcher, file dialogs, the other functions of `script_module`, the packs of legacy_sound, and the curl, git and redis plugins. `base64_decode()` should report invalid input.

### nvgt.dll
The engine can be built as a shared library with a C interface, see library/nvgt_library.h. What remains:
* Build and test it on Linux and macOS, and run the tests in library/test automatically.
* Ship it with the releases.
* Parameters of any type and results that are references in functions of the host.
* The app_init, app_iterate, app_event and app_quit callbacks.
* Several engines in one process, which requires removing the global state.
* Ready-made bindings for other languages than Python.

### wrap more of Poco
Poco is a massive library with many useful classes that touch on many areas, from networking to our datetime facility to several other utilities. Notification queues, configuration, multicast and logging have been done as `thread_queue`, `layered_configuration`, `datagram_socket` and rotating_log.nvgt. The dialog socket and raw socket remain, with a low priority.

### package managers
This is a long-term goal, but consider figuring out how to create an apt repo / get on homebrew / other package managers for easy installs of NVGT.

### IOS
Games can be compiled for IOS, but this platform has received far less testing than the others. Gestures, motion sensors, `tts_voice`, recording and interruptions such as phone calls need to be tried on real devices. The steps in Releasing for macOS and iOS should be followed once with a real game, a Mac and an iPhone: signing, notarization, the icon, installation and an upload to TestFlight were only tested with replacements for Apple's tools. UIRequiresFullScreen must be replaced before the stub is built with the SDK for IOS 27.

### Android touchups
Bundled assets and the gesture includes were only tested on a computer, with a simulated package and simulated fingers. They need to be tried on real devices, also with TalkBack: playing, streaming and seeking in assets, listing directories, and all gestures. Listing assets requires SDL 3.4.8 or newer in the Android development files.

## Code improvements
This section specifically lists tasks we wish to perform related to NVGT's c++ code, repository, or other backend. Other than performance, items here should rarely affect application functionality but are instead designed to allow developers to engage in a bit less painful wincing when reading or contributing to NVGT's code.
