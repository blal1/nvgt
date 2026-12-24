# dgetb
Get a boolean value out of a dictionary.

`bool dgetb(dictionary@ the_dictionary, const string&in key, bool def = false);`

## Arguments:
* dictionary@ the_dictionary: a handle to the dictionary to get the value from.
* const string&in key: the key of the value to look up.
* bool def = false: the value to return if the key wasn't found.

## Returns:
bool: the value for the particular key in the dictionary, or the default value if it wasn't found, can't be converted to a boolean, or the dictionary is null.
