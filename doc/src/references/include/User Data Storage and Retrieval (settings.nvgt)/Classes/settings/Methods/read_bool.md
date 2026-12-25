# read_bool
Reads a boolean value.

`bool settings::read_bool(string&in key, bool default_value = false);`

## Arguments:
* string&in key: the key to look for.
* bool default_value = false: the value to return if the key doesn't exist.

## Returns:
bool: the value of the key, or the default value if it doesn't exist or the object isn't active.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	alert("Music", cfg.read_bool("music", true) ? "on" : "off"); // Displays on, the default value.
	cfg.write_bool("music", false);
	alert("Music", cfg.read_bool("music", true) ? "on" : "off"); // Displays off.
	cfg.remove_product(); // Only because this is an example.
}
```
