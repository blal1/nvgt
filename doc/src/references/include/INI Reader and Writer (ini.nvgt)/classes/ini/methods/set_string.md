# set_string
Set a string in the INI data given a section name, a key and a value.

`bool ini::set_string(const string&in section, const string&in key, const string&in value);`

## Arguments:
* const string&in section: the section to put this key/value pair in (leave empty to add at the top of the file without a section).
* const string&in key: the name of the key.
* const string&in value: the value to set.

## Returns:
bool: true if the string was successfully written, false otherwise.

## Remarks:
The section must exist, use `create_section()` to create it. If the key exists already, its value is replaced.
