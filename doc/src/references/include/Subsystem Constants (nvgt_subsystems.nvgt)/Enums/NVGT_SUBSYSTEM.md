# NVGT_SUBSYSTEM
The parts of NVGT that a script module can be given access to.

* NVGT_SUBSYSTEM_GENERAL: the basic types and functions, such as strings, arrays, dictionaries, math, random numbers and exceptions, but also the physics engine.
* NVGT_SUBSYSTEM_FS: files, directories and packs.
* NVGT_SUBSYSTEM_DATA: compression, encryption, hashes, encodings and data formats such as JSON.
* NVGT_SUBSYSTEM_SOUND: the sound system.
* NVGT_SUBSYSTEM_SPEECH: screen readers and text to speech voices.
* NVGT_SUBSYSTEM_INPUT: the keyboard, mouse, joysticks and touch screens.
* NVGT_SUBSYSTEM_NET: the network and internet functions.
* NVGT_SUBSYSTEM_MAP: the coordinate_map class.
* NVGT_SUBSYSTEM_SCRIPTING: script modules, so that a script can load other scripts itself.
* NVGT_SUBSYSTEM_DATETIME: the date and time, ticks and timers.
* NVGT_SUBSYSTEM_TMRQ: the timer_queue class.
* NVGT_SUBSYSTEM_UI: windows, message boxes and other dialogs.
* NVGT_SUBSYSTEM_OS: information about the system and functions that affect the program as a whole, such as exit().
* NVGT_SUBSYSTEM_PATHFINDER: the pathfinder class.
* NVGT_SUBSYSTEM_VC: reserved for voice chat, nothing uses it at this time.
* NVGT_SUBSYSTEM_TERMINAL: the console, such as print() and println().
* NVGT_SUBSYSTEM_SQLITE3: the nvgt_sqlite plugin.
* NVGT_SUBSYSTEM_GIT: the git2nvgt plugin.
* NVGT_SUBSYSTEM_DLLCALL: calling functions of native libraries.
* NVGT_SUBSYSTEM_RAW_MEMORY: direct access to memory.
* NVGT_SUBSYSTEM_UNCLASSIFIED: what fits nowhere else, such as the profiler, garbage collector settings and coroutines, and any plugin that doesn't choose another subsystem.
* NVGT_SUBSYSTEM_EVERYTHING: all of the above.
* NVGT_SUBSYSTEM_SCRIPTING_SANDBOX: GENERAL, DATA and DATETIME together. This is a good starting point for scripts that you don't trust.

## Remarks:
Each constant except for the last 2 is a single bit, so they can be combined with the `|` operator.

NVGT_SUBSYSTEM_DLLCALL and NVGT_SUBSYSTEM_RAW_MEMORY let a script do anything that your program can do, so never give them to code that you don't trust.

## Example:

```NVGT
#include "nvgt_subsystems.nvgt"

void main() {
	// Allow the sandbox, sound and speech.
	uint mask = NVGT_SUBSYSTEM_SCRIPTING_SANDBOX | NVGT_SUBSYSTEM_SOUND | NVGT_SUBSYSTEM_SPEECH;
	bool files = (mask & NVGT_SUBSYSTEM_FS) != 0;
	alert("Access", files ? "The script can use files." : "The script can't use files.");
}
```
