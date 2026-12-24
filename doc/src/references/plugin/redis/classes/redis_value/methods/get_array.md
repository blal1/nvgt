# get_array
Get the array of values.

`array<redis_value@>@ redis_value::get_array() const;`

## Returns:
array<redis_value@>@: an array of redis_value objects, or an empty array if this is not an array type.

## Remarks:
If the value is a null array, which exec() returns for a transaction that was aborted, this throws an exception.
