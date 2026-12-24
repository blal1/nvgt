# hincrbyfloat
Increment the float value of a hash field by a specified amount.

`double redis_client::hincrbyfloat(const string&in key, const string&in field, double increment);`

## Arguments:
* const string&in key: the key of the hash.
* const string&in field: the field name.
* double increment: the amount to add.

## Returns:
double: the new value of the field after incrementing, or 0 if the command failed.
