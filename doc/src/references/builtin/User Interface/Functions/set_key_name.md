# set_key_name
Sets a custom name for a key.

`bool set_key_name(int key, const string&in name);`

## Arguments:
* int key: the key to rename, one of the values in the `key_code` enum.
* const string&in name: the new name for the key.

## Returns:
bool: true if the name was set, false if the key code is invalid or the name is empty.

## Remarks:
This changes what `get_key_name()` returns for the key and which name `get_key_code()` recognizes for it. This can be useful to translate the names or to make them friendlier. It has no effect on the keyboard itself.

The custom name remains until the program ends or until you set a different one. The original name isn't kept, so store the result of `get_key_name()` first if you want to restore it.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	// Translate a few names to French.
	set_key_name(KEY_SPACE, "Espace");
	set_key_name(KEY_RETURN, "Entrée");
	set_key_name(KEY_LEFT, "Flèche gauche");
	alert("Names", get_key_name(KEY_SPACE) + ", " + get_key_name(KEY_RETURN) + ", " + get_key_name(KEY_LEFT));
}
```
