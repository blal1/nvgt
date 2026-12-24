# dgetb
Get a boolean value out of a dictionary.

`bool dgetb(dictionary@ d, const string&in key, bool def = false);`

## Arguments:
* dictionary@ d: a handle to the dictionary to get the value from.
* const string&in key: the key of the value to look up.
* bool def = false: the value to return if the key wasn't found.

## Returns:
bool: the value for the particular key in the dictionary, or the default value if it wasn't found or the dictionary is null.

## Remarks:
Values of other types are converted. A number is true unless it is 0. A string is always true, even if it is empty or contains the word false.
