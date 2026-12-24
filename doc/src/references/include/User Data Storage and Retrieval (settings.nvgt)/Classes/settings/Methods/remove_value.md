# remove_value
Removes a key and its value.

`bool settings::remove_value(const string&in value_name);`

## Arguments:
* const string&in value_name: the key to remove.

## Returns:
bool: true on success, false if the key doesn't exist, the object isn't active or the file can't be saved.

## Remarks:
Like the methods that write a value, this saves the file at once if `instant_save` is true. Otherwise call `dump()` when you are done.
