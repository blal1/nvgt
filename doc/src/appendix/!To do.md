# To do list
NVGT is still a relatively young project with many areas that need improvement, and there are also several long-term goals for this project that are not yet realized. This document attempts to keep track of any intended development activity that has not yet taken place, both for existing NVGT developers and for anyone looking to find a way to help contribute to the engine. When you finish an item, please remove it from this list.

## User facing items
Items in this section generally affect end-users in some way and are not related directly to the codebase. Items may include classes we intend to add to the engine or areas of the website we wish to improve.

### VSCode extension
The extension in extra/vscode is ready to be packaged. It still has to be tried with NVDA, JAWS, VoiceOver and Orca, following its ACCESSIBILITY.md, and published in the Marketplace, following its DEVELOPMENT.md.

### Message boxes outside of Windows
The dialogs of macOS, IOS, Linux and Android need a test on real systems with VoiceOver, Orca and TalkBack. Use iphone.nvgt, orca_dialogs.nvgt and phone.nvgt in test/interact for this.

### get_last_error()
test/linux/run.sh tests Speech Dispatcher and zenity on Linux, but has to pass there once. kdialog was only tested with a replacement.

### nvgt.dll
The engine can be built as a shared library with a C interface, see library/nvgt_library.h. What remains:
* The release workflow builds, tests and ships the library and its bindings, but this has not run yet on Linux, macOS and ARM64.
* A program can't limit what a script may use, as script_module::set_permissions does, and a function of the host can't find out which script called it.
* Acoustic materials of physics that a script has defined stay for the next engine.
* An example with one process per engine. Several engines in one process aren't planned, as this would require removing the global state: load several scripts into one engine, or use several processes.

### package managers
The release workflow makes a Debian package and the files for winget, Scoop, Homebrew and an apt repository, and installs them to test them, see Packaging NVGT for Package Managers. This has to run once. The packages must then be published: those for winget, Scoop and Homebrew by hand, and the apt repository with a signing key and its own workflow.

### IOS
Games can be compiled for IOS, but this platform has received far less testing than the others. Run test/interact/iphone.nvgt on a real iPhone, with and without VoiceOver, also with a phone call while something plays or records. The steps in Releasing for macOS and iOS should be followed once with a real game, a Mac and an iPhone: signing, notarization, the icon, installation and an upload to TestFlight were only tested with replacements for Apple's tools. Try changing the size of the window once the stub is built with the SDK for IOS 27.

### Android touchups
Bundled assets, gestures and dialogs were only tested on a computer, with a simulated package, simulated fingers and replaced dialogs. Run test/interact/phone.nvgt on real devices, once with TalkBack and once without.

### Smaller issues
* On Linux, the first call of screen_reader_speak after Speech Dispatcher was restarted can fail and lose its text. The Prism library can also close a file of the program if it loses the connection to Speech Dispatcher and libspeechd is older than 0.12.
* The main thread can't stop waiting in the wait method of an atomic when another thread ends the program.
* If a function had an object in an earlier block, an object that is created in a try block later may never be destroyed when an exception is caught there. A mutex_lock can then keep its mutex locked.

## Code improvements
This section specifically lists tasks we wish to perform related to NVGT's c++ code, repository, or other backend. Other than performance, items here should rarely affect application functionality but are instead designed to allow developers to engage in a bit less painful wincing when reading or contributing to NVGT's code.
