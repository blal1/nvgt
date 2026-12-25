# clear
Removes all values.

`bool settings::clear(bool completely = true);`

## Arguments:
* bool completely = true: true to delete the file as well, false to only empty the data in memory.

## Returns:
bool: true on success, false if the object isn't active or there was no file to delete.

## Remarks:
The object stays active, so you can write new values right away.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	cfg.write_number("volume", 80);
	cfg.clear();
	alert("Volume", cfg.exists("volume") ? "still there" : "removed"); // Displays removed.
	cfg.write_number("volume", 50); // The object can still be used.
	cfg.remove_product(); // Only because this is an example.
}
```
