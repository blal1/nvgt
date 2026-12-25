# write_bool
Stores a boolean value.

`bool settings::write_bool(string&in key, bool value);`

## Arguments:
* string&in key: the key to write to.
* bool value: the value to store.

## Returns:
bool: true on success, false if the object isn't active or the file could not be saved.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	cfg.write_bool("music", false);
	alert("Music", cfg.read_bool("music") ? "on" : "off"); // Displays off.
	cfg.remove_product(); // Only because this is an example.
}
```
