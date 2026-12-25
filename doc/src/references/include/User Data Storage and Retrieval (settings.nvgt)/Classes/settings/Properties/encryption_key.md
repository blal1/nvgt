# encryption_key
The key to encrypt the file with. By default this is empty, and the file is not encrypted.

`string settings::encryption_key;`

## Remarks:
Set this before you call `setup()`, because an existing file is decrypted there. The method `bool set_encryption(const string&in key);` does the same as assigning to this property, and always returns true.

If you give a game that already has unencrypted settings a key, the old file can't be read any more. Use another `filename` in this case.

If the file was saved with another key, `setup()` returns false and leaves the file as it is.

## Example:
```NVGT
#include "settings.nvgt"

void main() {
	settings cfg;
	cfg.encryption_key = "a long random text"; // Before setup.
	if (!cfg.setup("Example company", "Example game", true)) {
		alert("Error", "The settings can't be read. Perhaps they were saved with another key.");
		return;
	}
	cfg.write_number("coins", 25);
	string contents = file_get_contents("Example company/Example game/settings.ini");
	alert("Readable in the file", contents.find("coins") > -1 ? "yes" : "no"); // Displays no.
	alert("Coins", cfg.read_number("coins")); // Displays 25.
	cfg.remove_product(); // Only because this is an example.
}
```
