# read_number
Reads a number.

`double settings::read_number(const string&in key, double default_value = 0);`

## Arguments:
* const string&in key: the key to look for.
* double default_value = 0: the value to return if the key doesn't exist.

## Returns:
double: the value of the key, or the default value if it doesn't exist or the object isn't active.

## Remarks:
Read a value with the method that matches the one it was written with.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	alert("Volume", cfg.read_number("volume", 100)); // Displays 100, the default value.
	cfg.write_number("volume", 80);
	alert("Volume", cfg.read_number("volume", 100)); // Displays 80.
	cfg.remove_product(); // Only because this is an example.
}
```
