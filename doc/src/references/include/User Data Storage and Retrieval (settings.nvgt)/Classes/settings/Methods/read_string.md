# read_string
Reads a string.

`string settings::read_string(const string&in key, const string&in default_value = "");`

## Arguments:
* const string&in key: the key to look for.
* const string&in default_value = "": the value to return if the key doesn't exist.

## Returns:
string: the value of the key, or the default value if it doesn't exist or the object isn't active.

## Remarks:
Read a value with the method that matches the one it was written with.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	alert("Name", cfg.read_string("name", "Unknown")); // Displays Unknown, the default value.
	cfg.write_string("name", "Alex");
	alert("Name", cfg.read_string("name", "Unknown")); // Displays Alex.
	cfg.remove_product(); // Only because this is an example.
}
```
