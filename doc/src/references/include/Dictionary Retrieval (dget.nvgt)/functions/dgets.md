# dgets
Get a string value out of a dictionary.

`string dgets(dictionary@ the_dictionary, const string&in key, string def = "");`

## Arguments:
* dictionary@ the_dictionary: a handle to the dictionary to get the value from.
* const string&in key: the key of the value to look up.
* string def = "": the value to return if the key wasn't found.

## Returns:
string: the value for the particular key in the dictionary, or the default value if it wasn't found, isn't a string, or the dictionary is null.

## Remarks:
Numbers are not converted to strings. If the value could be a number, use dgetn.
