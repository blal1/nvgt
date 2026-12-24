# dgetn
Get a numeric value out of a dictionary.

`double dgetn(dictionary@ d, const string&in key, double def = 0.0);`

## Arguments:
* dictionary@ d: a handle to the dictionary to get the value from.
* const string&in key: the key of the value to look up.
* double def = 0.0: the value to return if the key wasn't found.

## Returns:
double: the value for the particular key in the dictionary, or the default value if it wasn't found, isn't a number, or the dictionary is null.

## Remarks:
Integers are returned as a double too, and a boolean is returned as 1 or 0. A string is never converted, even if it contains a number. A double can't represent every integer above 9007199254740992 exactly, so read very large ones with the dictionary's own `get` method and an int64 variable.
