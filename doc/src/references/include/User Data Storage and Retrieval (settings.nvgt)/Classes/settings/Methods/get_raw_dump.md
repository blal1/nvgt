# get_raw_dump
Returns the data as it would be written to the file, without encryption.

`string settings::get_raw_dump();`

## Returns:
string: the data in the format you chose in `setup()`, or an empty string if the object isn't active.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	cfg.write_number("volume", 80);
	cfg.write_string("name", "Alex");
	alert("The file contains", cfg.get_raw_dump());
	cfg.remove_product(); // Only because this is an example.
}
```
