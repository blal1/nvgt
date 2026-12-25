# dump
Save the data to the file.

`bool settings::dump();`

## Returns:
bool: true on success, false on failure.

## Remarks:
You need this if `instant_save` is false. The `close()` method saves as well by default.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.instant_save = false;
	cfg.setup("Example company", "Example game", true);
	cfg.write_number("volume", 80);
	cfg.write_bool("music", true); // Nothing is in the file yet.
	if (!cfg.dump()) alert("Error", "The settings could not be saved.");
	else alert("Saved", "Both values were written at once.");
	cfg.remove_product(); // Only because this is an example.
}
```
