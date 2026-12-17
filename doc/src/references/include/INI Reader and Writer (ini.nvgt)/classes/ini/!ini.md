# ini
This class provides reading and writing of INI configuration files, a simple text format with sections and key-value pairs.

`ini(string filename = "");`

## Arguments:
* string filename = "": an optional filename to load on object creation. Note that doing it this way makes it more difficult to instantly tell if there was a problem due to the lack of a return value, so you must then evaluate `ini::get_error_line() == 0` to verify a successful load.

## Remarks
INI files use this format:
```
[section_name]
key = value
another_key = another value

[another_section]
setting = 123
```

Keys outside any section header are stored in a blank section. The class preserves section and key order, though whitespace and comments may not be preserved when saving.

## Example
```nvgt
#include "ini.nvgt"

void main() {
	ini config;

	// Writing configuration
	config.set_string("player", "name", "Alex");
	config.set_double("player", "health", 100.0);
	config.set_bool("audio", "music_enabled", true);
	config.set_string("audio", "volume", "75");
	config.save("game_config.ini");

	// Reading configuration
	ini loaded;
	if (loaded.load("game_config.ini")) {
		string name = loaded.get_string("player", "name", "Unknown");
		double health = loaded.get_double("player", "health", 100.0);
		bool music = loaded.get_bool("audio", "music_enabled", true);
		alert("Config", "Player: " + name + ", Health: " + health + ", Music: " + music);
	} else {
		alert("Error", loaded.get_error_text());
	}
}
```
