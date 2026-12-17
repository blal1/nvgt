# set_key_name
Sets a custom name for a key code.

`bool set_key_name(int key, const string&in name);`

## Arguments:
* int key: the key code to rename.
* const string&in name: the new name for the key.

## Returns:
bool: true if the name was set successfully, false otherwise.

## Remarks:
This function allows you to override the default name returned by `get_key_name()` for a specific key. This can be useful for localization or for displaying more user-friendly key names in your game's UI.

The custom name persists until the program ends or until you set a different name.

## Example:
```NVGT
void main() {
	set_key_name(KEY_SPACE, "Jump Key");
	alert("Custom Name", get_key_name(KEY_SPACE)); // Shows "Jump Key"
}
```
