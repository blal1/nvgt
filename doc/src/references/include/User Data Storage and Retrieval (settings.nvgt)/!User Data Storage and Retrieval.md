# User Data Storage and Retrieval (settings.nvgt)
This include saves the small pieces of data that a game must remember between runs, such as the volume, the name of the player or a high score. Each value has a name and is written to a file in the user's application data directory.

`#include "settings.nvgt"`

Create a `settings` object, call its `setup()` method with the names of your company and product, then use the read and write methods. Everything is written to the disk at once unless you set `instant_save` to false.

## Formats
The fourth argument of `setup()` selects how the file is stored:
* ini, the default: a text file with the extension .ini.
* json: a text file with the extension .json.
* nvgt: a serialized dictionary with the extension .dat.

All of them can be encrypted. You can add a format of your own, see `settings_helper`.

## Requirements
The include works on all platforms and needs no plugin. It includes ini.nvgt. There is nothing to call in your game loop. A settings object isn't protected against use from several threads at once.

For large amounts of data, such as the state of a whole world, use a file of your own or a database instead, because each change writes the whole file again.

## Example
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	if (!cfg.setup("Example company", "Example game", false)) {
		alert("Error", "The settings could not be loaded.");
		return;
	}
	double best = cfg.read_number("high_score", 0);
	double score = random(1, 100);
	if (score > best) {
		cfg.write_number("high_score", score);
		alert("New record", "You scored " + score + " points.");
	} else alert("Game over", "You scored " + score + " points. The record is " + best + ".");
	cfg.close();
}
```
