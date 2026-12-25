# get_int
Get a setting as an integer.

`int64 layered_configuration::get_int(const string&in key, int64 default_value = 0) const;`

## Arguments:
* const string&in key: the key.
* int64 default_value = 0: what to return if no layer has this setting or if it isn't a number.

## Returns:
int64: the value or the default.

## Remarks:
Hexadecimal numbers such as 0x1F are understood. A fraction is cut off.

The range is not checked. If a file from somebody else could contain any number, limit it yourself, for example with clamp.
