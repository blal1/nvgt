# Log Kit (log_kit.nvgt)

This include provides the `log_kit` class, which writes messages of different levels to a log file with a single call each. It is built on the `logger` class of `logger.nvgt`. Use `logger` directly if you want to collect entries and write them all at once, or need full control over the format.

**Important:** This include is not among the ones shipped in the include directory of NVGT. It is located at `extra/includes/log_kit.nvgt` in NVGT's source repository. Copy the file to the folder of your project, and the examples on this page will work as they are.

## log_kit
Create an object that writes to a log file.

`log_kit(string filename = "log.log", bool log_at_startup = false, string startup_text = "");`

### Arguments:
* string filename = "log.log": the file to write to. It is created if it doesn't exist.
* bool log_at_startup = false: if true, `startup_text` is logged as soon as the object is created.
* string startup_text = "": the text to log at startup.

### Remarks:
Every message is added to the end of the file and written immediately, so the log is up to date even if the game crashes right after. As this opens the file each time, don't log from code that runs in every iteration of your main loop.

If the file can't be opened, `logger` shows an alert box. A relative filename is looked up in the current directory, which a player may not be allowed to write to if your game is installed in a system folder, so consider a path within `DIRECTORY_APPDATA`.

## Methods that write a message
Each of them takes the text to write, and puts the name of the level on a line of its own before it.

* `void log(string text);` Writes the text alone, without a level.
* `void log_info(string text);` Writes "info."
* `void log_warning(string text);` Writes "warning!"
* `void log_error(string text);` Writes "error!"
* `void log_fatal(string text);` Writes "fatal!" It doesn't end the program, call `exit()` yourself if it should.
* `void debug_log(string text);` Writes "debug." It does nothing unless debugging has been turned on.
* `void generate_system_log();` Writes the architecture of the processor, the name and version of the operating system, the number of processors, and the host name and node id of the computer. The host name and node id can identify the player, so tell them before you ask for such a log.

## Other methods
* `void toggle_debug(bool toggle);` Turns the messages of `debug_log()` on or off. They are off by default.
* `void toggle_date_all(bool toggle);` Sets whether the date and time are written in front of each message. They aren't by default. As the startup text is written in the constructor, it never has a date.
* `void delete_log();` Deletes the log file. The next message creates it again.

## Properties
* `bool debug;` Whether `debug_log()` writes anything.
* `string filename;` The file that is written to. It can be changed at any time.
* `logger l;` The underlying logger object. Use it to change `l.date_format`, for example.
* `bool log_at_startup;` and `string startup_text;` hold what was given to the constructor. Changing them later has no effect.

## Example

```NVGT
#include "log_kit.nvgt"

void main() {
	log_kit l("example.log");
	l.toggle_date_all(true);
	l.log("The game has started.");
	int health = 150;
	if (health > 100) l.log_warning("Health is above 100: " + health);
	l.debug_log("This is not written, because debugging is off.");
	l.toggle_debug(true);
	l.debug_log("This is written.");
	alert("Contents of the log", file_get_contents("example.log"));
	l.delete_log();
}
```
