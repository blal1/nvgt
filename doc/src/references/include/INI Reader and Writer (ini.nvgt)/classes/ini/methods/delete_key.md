# delete_key
Delete a key from a given section.

`bool ini::delete_key(const string&in section, const string&in key);`

## Arguments:
* const string&in section: the name of the section the key is stored in (if any).
* const string&in key: the name of the key to delete.

## Returns:
bool: true if the key was successfully deleted, false and sets an error if the key you want to delete doesn't exist or if the key name is invalid.
