# settings
This class is designed to save and load data from files in various formats, providing a high-level way to persist user preferences and game data.

`settings();`

## Remarks
When this object is first constructed, it will not be active. To activate it you must call the `setup` method, specifying the company name, product name, and optionally the format you wish to use. Please see the setup method documentation for more information and a list of supported formats (ini, json, nvgt).

Key features:
* Automatic save location handling (application data directory or local path)
* Optional encryption with `encryption_key` property
* Instant save mode (enabled by default) or manual dump
* Support for strings and numbers

Unlike the original BGT settings object, this does not use the Windows registry.

## Example
```nvgt
#include "settings.nvgt"

void main() {
	settings cfg;

	// Setup with company/product (saves to AppData or local folder)
	if (!cfg.setup("MyCompany", "MyGame", false, "ini")) {
		alert("Error", "Could not initialize settings");
		return;
	}

	// Writing values (auto-saves with instant_save = true)
	cfg.write_string("player_name", "Alex");
	cfg.write_number("high_score", 9500);
	cfg.write_number("volume", 0.75);

	// Reading values with defaults
	string name = cfg.read_string("player_name", "Guest");
	double score = cfg.read_number("high_score", 0);
	double volume = cfg.read_number("volume", 1.0);

	alert("Loaded", "Name: " + name + ", Score: " + score + ", Volume: " + volume);

	// Check if a value exists
	if (cfg.exists("player_name"))
		alert("Info", "Player name is saved");

	cfg.close();
}
```

For encrypted settings:
```nvgt
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.encryption_key = "my_secret_key_123";
	cfg.setup("MyCompany", "MyGame", false, "nvgt");
	cfg.write_string("license_key", "XXXX-YYYY-ZZZZ");
	cfg.close();
}
```
