# NVGT_SUBSYSTEM
Enumeration of subsystem access flags for controlling script permissions.

```NVGT
enum NVGT_SUBSYSTEM {
	NVGT_SUBSYSTEM_GENERAL = 0x01,
	NVGT_SUBSYSTEM_FS = 0x02,
	NVGT_SUBSYSTEM_DATA = 0x04,
	NVGT_SUBSYSTEM_SOUND = 0x08,
	NVGT_SUBSYSTEM_SPEECH = 0x10,
	NVGT_SUBSYSTEM_INPUT = 0x20,
	NVGT_SUBSYSTEM_NET = 0x40,
	NVGT_SUBSYSTEM_MAP = 0x80,
	NVGT_SUBSYSTEM_SCRIPTING = 0x100,
	NVGT_SUBSYSTEM_DATETIME = 0x200,
	NVGT_SUBSYSTEM_TMRQ = 0x400,
	NVGT_SUBSYSTEM_UI = 0x800,
	NVGT_SUBSYSTEM_OS = 0x1000,
	NVGT_SUBSYSTEM_PATHFINDER = 0x2000,
	NVGT_SUBSYSTEM_VC = 0x4000,
	NVGT_SUBSYSTEM_TERMINAL = 0x8000,
	NVGT_SUBSYSTEM_SQLITE3 = 0x10000,
	NVGT_SUBSYSTEM_GIT = 0x20000,
	NVGT_SUBSYSTEM_DLLCALL = 0x40000,
	NVGT_SUBSYSTEM_RAW_MEMORY = 0x80000,
	NVGT_SUBSYSTEM_UNCLASSIFIED = 0x80000000,
	NVGT_SUBSYSTEM_EVERYTHING = 0xffffffff,
	NVGT_SUBSYSTEM_SCRIPTING_SANDBOX = NVGT_SUBSYSTEM_GENERAL | NVGT_SUBSYSTEM_DATA | NVGT_SUBSYSTEM_DATETIME
};
```

## Values:

| Constant | Value | Description |
|----------|-------|-------------|
| NVGT_SUBSYSTEM_GENERAL | 0x01 | Core language functions |
| NVGT_SUBSYSTEM_FS | 0x02 | File system access |
| NVGT_SUBSYSTEM_DATA | 0x04 | Data structures and serialization |
| NVGT_SUBSYSTEM_SOUND | 0x08 | Audio playback |
| NVGT_SUBSYSTEM_SPEECH | 0x10 | Text-to-speech |
| NVGT_SUBSYSTEM_INPUT | 0x20 | Keyboard/mouse/joystick input |
| NVGT_SUBSYSTEM_NET | 0x40 | Networking |
| NVGT_SUBSYSTEM_MAP | 0x80 | Map/coordinate systems |
| NVGT_SUBSYSTEM_SCRIPTING | 0x100 | Dynamic script execution |
| NVGT_SUBSYSTEM_DATETIME | 0x200 | Date and time functions |
| NVGT_SUBSYSTEM_TMRQ | 0x400 | Timer queue |
| NVGT_SUBSYSTEM_UI | 0x800 | User interface (windows, dialogs) |
| NVGT_SUBSYSTEM_OS | 0x1000 | Operating system functions |
| NVGT_SUBSYSTEM_PATHFINDER | 0x2000 | Pathfinding algorithms |
| NVGT_SUBSYSTEM_VC | 0x4000 | Voice chat |
| NVGT_SUBSYSTEM_TERMINAL | 0x8000 | Terminal/console functions |
| NVGT_SUBSYSTEM_SQLITE3 | 0x10000 | SQLite database access |
| NVGT_SUBSYSTEM_GIT | 0x20000 | Git integration |
| NVGT_SUBSYSTEM_DLLCALL | 0x40000 | Native DLL calls |
| NVGT_SUBSYSTEM_RAW_MEMORY | 0x80000 | Raw memory access |
| NVGT_SUBSYSTEM_UNCLASSIFIED | 0x80000000 | Unclassified functions |
| NVGT_SUBSYSTEM_EVERYTHING | 0xffffffff | All subsystems |
| NVGT_SUBSYSTEM_SCRIPTING_SANDBOX | (combined) | Safe sandbox: general + data + datetime |

## Example:

```NVGT
#include "nvgt_subsystems.nvgt"

void main() {
	// Allow sound and speech but nothing else risky
	uint safe_audio = NVGT_SUBSYSTEM_GENERAL | NVGT_SUBSYSTEM_DATA | 
	                  NVGT_SUBSYSTEM_SOUND | NVGT_SUBSYSTEM_SPEECH;
	
	// Everything except filesystem and networking
	uint no_io = NVGT_SUBSYSTEM_EVERYTHING & ~NVGT_SUBSYSTEM_FS & ~NVGT_SUBSYSTEM_NET;
	
	// Check if a mask includes filesystem access
	uint test_mask = NVGT_SUBSYSTEM_GENERAL | NVGT_SUBSYSTEM_FS;
	if ((test_mask & NVGT_SUBSYSTEM_FS) != 0) {
		println("Filesystem access is enabled");
	}
}
```
