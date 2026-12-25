# exists
Determines whether the key exists in the data.

`bool settings::exists(const string&in key);`

## Arguments:
* const string&in key: the key to look for.

## Returns:
bool: true if the key exists, false otherwise.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	if (!cfg.exists("name")) {
		alert("Welcome", "This is the first time that you play.");
		cfg.write_string("name", "Alex");
	}
	alert("Name", cfg.read_string("name")); // Displays Alex.
	cfg.remove_product(); // Only because this is an example.
}
```
