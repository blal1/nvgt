# toml
Holds the data of a TOML document.

`toml();`

## Remarks:
The data consists of sections, which contain keys. Keys before the first section belong to a root section, whose name is an empty string. The order of sections and keys is kept.

Values are returned as a `var@`, or null if the key doesn't exist. Give `get()` a default value to avoid having to check for null.

## Example:
```NVGT
#include "toml.nvgt"

void main() {
	toml config;
	config.loads("""title = "My game"
[audio]
volume = 75 # Percent
music = true
""");
	string title = config.get("", "title", "Untitled");
	int volume = config.get("audio", "volume", 100);
	int pitch = config.get("audio", "pitch", 100); // Doesn't exist.
	alert(title, "Volume " + volume + ", pitch " + pitch);
	config.set("audio", "volume", volume - 10);
	config.save("config.toml");
}
```
