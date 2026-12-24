# ini
Reads and writes INI configuration files, a simple text format with sections and pairs of keys and values.

`ini(string filename = "");`

## Arguments:
* string filename = "": an optional file to load on creation. As a constructor can't return whether this worked, check that `get_error_line()` returns 0 afterwards, or use the `load()` method instead.

## Remarks:
An INI file looks like this:

```
name=Alex

; This line is a comment.
[audio]
volume=75
music=1
```

* A section begins with its name in brackets. Keys before the first section have no section. In all methods of this class, use an empty string as the section name for them.
* A section must exist before you can set a key in it, so call `create_section()` first. The setters return false if it doesn't.
* Lines must end with a carriage return and a line feed, as text files on Windows do. The files that this class writes are always like this. If you load text with other line endings, call `replace("\n", "\r\n")` on it and use `load_string()`.
* Names of sections and keys may contain English letters, digits, single spaces and the characters `$ ' * - . : _ ~`. Upper and lower case letters are different.
* A semicolon begins a comment, also after a value. If a value that you set contains a semicolon, it is written with a backslash in front of it, so that it is still there when the file is loaded again.
* A value must not contain line breaks, or the file can't be loaded again. Spaces at the beginning and end of a value are lost when it is loaded.
* If something fails, `get_error_text()` tells you why.

## Example:
```NVGT
#include "ini.nvgt"

void main() {
	ini config;
	// Write the configuration.
	config.set_string("", "language", "English"); // This key has no section.
	config.create_section("player");
	config.set_string("player", "name", "Alex");
	config.set_double("player", "health", 87.5);
	config.create_section("audio");
	config.set_bool("audio", "music", true);
	if (!config.save("game_config.ini")) {
		alert("Error", config.get_error_text());
		return;
	}
	// Read it again.
	ini loaded;
	if (!loaded.load("game_config.ini")) {
		int line = loaded.get_error_line(); // Must be read before the text.
		alert("Error", loaded.get_error_text() + " in line " + line);
		return;
	}
	string name = loaded.get_string("player", "name", "Unknown");
	double health = loaded.get_double("player", "health", 100);
	bool music = loaded.get_bool("audio", "music", true);
	alert("Config", name + " has " + health + " health, and music is " + (music ? "on" : "off"));
}
```
