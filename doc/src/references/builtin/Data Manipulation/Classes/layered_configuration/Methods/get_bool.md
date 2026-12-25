# get_bool
Get a setting as a boolean.

`bool layered_configuration::get_bool(const string&in key, bool default_value = false) const;`

## Arguments:
* const string&in key: the key.
* bool default_value = false: what to return if no layer has this setting or if it isn't understood.

## Returns:
bool: the value or the default.

## Remarks:
The words true, yes, on and enabled are true, and false, no, off and disabled are false, in upper or lower case. A number is true if it isn't 0.
