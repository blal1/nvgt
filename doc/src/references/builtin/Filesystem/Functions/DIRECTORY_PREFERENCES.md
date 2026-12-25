# DIRECTORY_PREFERENCES
Returns a platform-appropriate directory path for storing application preferences and data.

`string DIRECTORY_PREFERENCES(const string& in company_name, const string& in application_name);`

## Arguments:
* const string& in company_name: your company or organization name.
* const string& in application_name: your application's name.

## Returns:
string: the full path to the preferences directory, with a trailing separator, or an empty string if it couldn't be found or created.

## Remarks:
This function returns a directory suitable for storing user-specific application data such as settings, save files, and configuration. The returned path is platform-specific:

* **Windows:** `C:\Users\<username>\AppData\Roaming\<company>\<app>\`
* **macOS:** `~/Library/Application Support/<company>/<app>/`
* **Linux:** `~/.local/share/<company>/<app>/`
* **Android:** The app's internal storage directory
* **iOS:** a directory in the application's own storage, which is deleted together with the application

The directory is created automatically if it doesn't exist. This is another name for the `get_preferences_path()` function, whose page has more advice on choosing the names.

## Example:
```NVGT
void main() {
	string folder = DIRECTORY_PREFERENCES("", "NVGT preferences example");
	if (folder.empty()) {
		alert("Error", "There is nowhere to save the settings.");
		return;
	}
	if (file_put_contents(folder + "config.txt", "volume=100\ndifficulty=normal\n")) alert("Settings saved in", folder);
	directory_delete(folder); // Only because this is an example.
}
```
