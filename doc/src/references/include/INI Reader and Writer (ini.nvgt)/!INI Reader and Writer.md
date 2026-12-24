# INI Reader and Writer
This include provides the `ini` class, which reads and writes INI files. This is a simple text format for configuration that people can edit with any text editor.

The order of sections and keys is kept when a file is loaded and saved again. Comments, blank lines and the spaces around keys and values are not, so they disappear from a file that somebody wrote by hand once your program saves it.

`#include "ini.nvgt"`

The include works on all platforms and needs no plugin. Nothing is written to the disk until you call `save()`, and there is nothing to call in a loop.

If you only want to remember settings of your game, the `settings` class in settings.nvgt is easier. It uses this include and chooses the location of the file itself.

## Example
```NVGT
#include "ini.nvgt"

void main() {
	ini config;
	config.load("game.ini"); // Fails if there is no such file yet, which leaves the object empty.
	double volume = config.get_double("audio", "volume", 80);
	alert("Volume", "The volume is " + volume);
	if (!config.section_exists("audio")) config.create_section("audio");
	config.set_double("audio", "volume", volume - 10);
	if (!config.save("game.ini")) alert("Error", config.get_error_text());
}
```
