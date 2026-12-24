# set_string_list, set_double_list, set_bool_list
Store an array of values in a single key.

1. `bool ini::set_string_list(const string&in section, const string&in key, string[]@ value, string sep = ",");`
2. `bool ini::set_double_list(const string&in section, const string&in key, double[]@ value, string sep = ",");`
3. `bool ini::set_bool_list(const string&in section, const string&in key, bool[]@ value, string sep = ",");`

## Arguments:
* const string&in section: the section to put the key in, or an empty string for no section. The section must exist.
* const string&in key: the name of the key.
* string[]@, double[]@ or bool[]@ value: the values to store.
* string sep = ",": the separator to write between the items. Only "," and ":" can be read again.

## Returns:
bool: true if the list was stored, false if the section doesn't exist or a name is invalid.

## Remarks:
Commas, colons and semicolons in the strings of a list are kept. Empty strings are left out. Read the list with the method of the same type, as described in "get_string_list, get_double_list, get_bool_list".
