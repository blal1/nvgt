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
Speech Dispatcher and the dialogs on Linux report errors, but this still has to be tested on Linux. Encoders don't report failed writes, because these can happen in the audio thread.

### nvgt.dll
The engine can be built as a shared library with a C interface, see library/nvgt_library.h. What remains:
* Build and test it on Linux and macOS, and run the tests in library/test automatically.
* Ship it with the releases.
* Parameters of any type and results that are references in functions of the host.
* The app_init, app_iterate, app_event and app_quit callbacks.
* Several engines in one process, which requires removing the global state.
* Ready-made bindings for other languages than Python.

### package managers
The release workflow makes a Debian package and the files for winget, Scoop, Homebrew and an apt repository, see Packaging NVGT for Package Managers. They still have to be tried on real systems and published, and the apt repository needs a signing key and a web server.

### IOS
Games can be compiled for IOS, but this platform has received far less testing than the others. Gestures, motion sensors, `tts_voice`, recording and interruptions such as phone calls need to be tried on real devices. The steps in Releasing for macOS and iOS should be followed once with a real game, a Mac and an iPhone: signing, notarization, the icon, installation and an upload to TestFlight were only tested with replacements for Apple's tools. UIRequiresFullScreen must be replaced before the stub is built with the SDK for IOS 27.

### Android touchups
Bundled assets and the gesture includes were only tested on a computer, with a simulated package and simulated fingers. They need to be tried on real devices, also with TalkBack: playing, streaming and seeking in assets, listing directories, and all gestures. Listing assets requires SDL 3.4.8 or newer in the Android development files.

### Smaller issues
* The main thread can't stop waiting for a mutex when another thread ends the program.
* A compiled game that is started through a symbolic link on Linux uses the directory of the link, so it doesn't find files next to the real executable.

## Code improvements
This section specifically lists tasks we wish to perform related to NVGT's c++ code, repository, or other backend. Other than performance, items here should rarely affect application functionality but are instead designed to allow developers to engage in a bit less painful wincing when reading or contributing to NVGT's code.
