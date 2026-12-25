# keys
Lists the keys of all values.

`string[]@ settings::keys();`

## Returns:
string[]@: the keys, or an empty array if there are none or the object isn't active.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.setup("Example company", "Example game", true);
	cfg.write_number("score_alex", 1200);
	cfg.write_number("score_sam", 950);
	string[]@ names = cfg.keys();
	for (uint i = 0; i < names.length(); i++) {
		if (names[i].starts_with("score_")) alert(names[i].substr(6), cfg.read_number(names[i]));
	}
	cfg.remove_product(); // Only because this is an example.
}
```
