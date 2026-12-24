# JSON Wrapper (json.nvgt)
This include provides the `json` class, which makes it easy to load, change and save data in the JSON format. This is a widely used text format for structured data.

NVGT has JSON support built in, in the form of `parse_json()`, `json_object` and `json_array`. This class wraps a `json_object`. Its load methods return false if the text is not valid, where the built-in function throws an exception, and it can load and save files directly.

## Example
```NVGT
#include "json.nvgt"

void main() {
	json config;
	if (!config.loadf("config.json")) config.set("volume", 80); // The first run, or the file is damaged.
	int volume = config["volume"];
	config.set("volume", volume - 5);
	config.save("config.json", 2);
	alert("Volume", "The volume was " + volume + ". Run this again and it is 5 lower.");
}
```
