# filename
The name of the file that the settings are stored in, without an extension. The default is "settings".

`string settings::filename;`

## Remarks:
Set this before you call `setup()`. Once the object is active, setting it does nothing.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.filename = "options"; // Before setup.
	cfg.setup("Example company", "Example game", true);
	cfg.write_number("volume", 80);
	alert("options.ini exists", file_exists("Example company/Example game/options.ini") ? "yes" : "no"); // Displays yes.
	cfg.remove_product(); // Only because this is an example.
}
```
