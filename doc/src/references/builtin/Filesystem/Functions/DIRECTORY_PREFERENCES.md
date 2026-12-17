# DIRECTORY_PREFERENCES
Returns a platform-appropriate directory path for storing application preferences and data.

`string DIRECTORY_PREFERENCES(const string& in company_name, const string& in application_name);`

## Arguments:
* const string& in company_name: your company or organization name.
* const string& in application_name: your application's name.

## Returns:
string: the full path to the preferences directory, with a trailing separator.

## Remarks:
This function returns a directory suitable for storing user-specific application data such as settings, save files, and configuration. The returned path is platform-specific:

* **Windows:** `C:\Users\<username>\AppData\Roaming\<company>\<app>\`
* **macOS:** `~/Library/Application Support/<company>/<app>/`
* **Linux:** `~/.local/share/<company>/<app>/`
* **Android:** The app's internal storage directory

The directory is created automatically if it doesn't exist. The function is equivalent to `get_preferences_path()`.

## Example:
```nvgt
void main() {
	string prefs_dir = DIRECTORY_PREFERENCES("MyCompany", "MyGame");
	alert("Preferences Directory", prefs_dir);
	
	// Save a configuration file
	string config_path = prefs_dir + "config.txt";
	file_put_contents(config_path, "volume=100\ndifficulty=normal\n");
}
```
