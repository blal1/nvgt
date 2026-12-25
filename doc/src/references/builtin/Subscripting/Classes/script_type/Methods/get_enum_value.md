# get_enum_value
Get the number that a value in the enum stands for.

`int64 script_type::get_enum_value(uint index);`

## Arguments:
* uint index: the index of the value, from 0 to get_enum_value_count() - 1.

## Returns:
int64: the number, or 0 if the index is out of range.