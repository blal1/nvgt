# settings
Saves simple values such as the volume, the player's name or a high score, and loads them again the next time your game runs.

`settings();`

## Remarks
A new object is not active. Call the `setup` method first, with the names of your company and product and optionally the format of the file (ini, json or nvgt).

* Each value has a key, which is a name that you choose. Values can be strings, numbers and booleans.
* The file is saved after each change. If you change many values at once, set `instant_save` to false and call `dump()` when you are done.
* You can also access values with the index operator, as in `cfg["volume"] = 80;`. This throws an exception if the object isn't active, or if the value isn't a string, a number or a boolean. Reading a key that doesn't exist gives an empty var.
* The index operator has to guess the type when it reads. In the ini format, 1, 0 and words such as yes, no, on and off come back as booleans, and numbers with a sign or a fraction as strings. In the nvgt format such words come back as booleans too, and booleans as numbers. Use `read_string`, `read_number` and `read_bool` if you want to be sure of the type.
* To encrypt the file, set `encryption_key` before you call `setup`. Somebody who takes your game apart may still find the key in it.

BGT has an object of the same name that stores its values in the Windows registry. This one always uses a file, and works on every platform. The third argument of `setup` has another meaning as well: in BGT it chose whether the values were shared by all users of the computer.

## Example
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	if (!cfg.setup("Example company", "Example game", false)) {
		alert("Error", "The settings could not be loaded.");
		return;
	}
	// The second argument is used if the key doesn't exist yet.
	string name = cfg.read_string("player_name", "Guest");
	double runs = cfg.read_number("runs", 0) + 1;
	bool music = cfg.read_bool("music", true);
	alert("Settings", "Hello, " + name + ". You started this " + runs + " times. Music is " + (music ? "on" : "off"));
	cfg.write_string("player_name", "Alex");
	cfg.write_number("runs", runs);
	cfg.write_bool("music", !music);
	cfg.close();
}
```
