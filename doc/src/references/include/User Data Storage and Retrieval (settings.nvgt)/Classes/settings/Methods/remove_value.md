# remove_value
Removes a key and its value.

`bool settings::remove_value(const string&in value_name);`

## Arguments:
* const string&in value_name: the key to remove.

## Returns:
bool: true on success, false if the key doesn't exist or the object isn't active.

## Remarks:
Unlike the methods that write a value, this doesn't save the file, even if `instant_save` is true. Call `dump()` afterwards.
