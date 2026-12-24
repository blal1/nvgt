# get_string
Fetch a string from the INI data given a section and key.

`string ini::get_string(const string&in section, const string&in key, const string&in default_value = "");`

## Arguments:
* const string&in section: the section to get the value from (if any).
* const string&in key: the key of the value.
* const string&in default_value = "": the default value to return if the key isn't found.

## Returns:
string: the value at the particular key if found, the default value if not.

## Remarks:
If the default value could also be a real one and you want to know whether the key exists, use `key_exists()`.
