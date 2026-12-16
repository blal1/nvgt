# get_string
Get the string value.

`string redis_value::get_string() const;`

## Returns:
string: the string value, or an empty string if this is not a string type. For integer types, returns the string representation of the number. For errors, returns the error message.
