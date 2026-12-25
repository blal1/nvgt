# remove_value
Removes a key and its value.

`bool settings::remove_value(const string&in value_name);`

## Arguments:
* const string&in value_name: the key to remove.

## Returns:
bool: true on success, false if the key doesn't exist, the object isn't active or the file can't be saved.

## Remarks:
Like the methods that write a value, this saves the file at once if `instant_save` is true. Otherwise call `dump()` when you are done.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	cfg.write_string("last_server", "example.com");
	cfg.remove_value("last_server");
	alert("Last server", cfg.read_string("last_server", "none")); // Displays none.
	cfg.remove_product(); // Only because this is an example.
}
```
