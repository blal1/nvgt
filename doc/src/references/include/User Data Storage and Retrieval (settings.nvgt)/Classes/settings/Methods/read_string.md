# read_string
Reads a string.

`string settings::read_string(const string&in key, const string&in default_value = "");`

## Arguments:
* const string&in key: the key to look for.
* const string&in default_value = "": the value to return if the key doesn't exist.

## Returns:
string: the value of the key, or the default value if it doesn't exist or the object isn't active.

## Remarks:
Read a value with the method that matches the one it was written with.
