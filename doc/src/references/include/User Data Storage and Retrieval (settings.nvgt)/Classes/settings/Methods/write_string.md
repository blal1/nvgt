# write_string
Stores a string.

`bool settings::write_string(const string&in key, const string&in value);`

## Arguments:
* const string&in key: the key to write to. If it exists already, its value is replaced.
* const string&in value: the string to store.

## Returns:
bool: true on success, false if the object isn't active or the file could not be saved.

## Remarks:
In the ini format, a key may only contain English letters, digits, single spaces and the characters `$ ' * - . : _ ~`.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	if (!cfg.write_string("name", "Alex")) alert("Error", "The name could not be saved.");
	else alert("Name", cfg.read_string("name")); // Displays Alex.
	cfg.remove_product(); // Only because this is an example.
}
```
