# get_string
Get a setting as a string.

`string layered_configuration::get_string(const string&in key, const string&in default_value = "") const;`

## Arguments:
* const string&in key: the key.
* const string&in default_value = "": what to return if no layer has this setting.

## Returns:
string: the value of the highest layer that has this setting, or the default.
