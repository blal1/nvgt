# get_bool
Fetch a boolean value from the INI data given a section and key.

`bool ini::get_bool(const string&in section, const string&in key, bool default_value = false);`

## Arguments:
* const string&in section: the section to get the value from (if any).
* const string&in key: the key of the value.
* bool default_value = false: the default value to return if the key isn't found.

## Returns:
bool: the value at the particular key if found, the default value if not.

## Remarks:
If the default value could also be a real one and you want to know whether the key exists, use `key_exists()`. The words 1, t, true, on, enabled and yes count as true, in upper or lower case. Any other text counts as false.
