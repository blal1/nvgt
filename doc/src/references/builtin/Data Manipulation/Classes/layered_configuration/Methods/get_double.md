# get_double
Get a setting as a decimal number.

`double layered_configuration::get_double(const string&in key, double default_value = 0) const;`

## Arguments:
* const string&in key: the key.
* double default_value = 0: what to return if no layer has this setting or if it isn't a number.

## Returns:
double: the value or the default. It is never infinite or "not a number".

## Remarks:
The decimal separator is always a point.
