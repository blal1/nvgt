# write_number
Stores a number.

`bool settings::write_number(const string&in key, double number);`

## Arguments:
* const string&in key: the key to write to. If it exists already, its value is replaced.
* double number: the number to store.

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
	if (!cfg.write_number("high_score", 1200)) alert("Error", "The score could not be saved.");
	else alert("High score", cfg.read_number("high_score")); // Displays 1200.
	cfg.remove_product(); // Only because this is an example.
}
```
