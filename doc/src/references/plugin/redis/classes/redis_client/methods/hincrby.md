# hincrby
Increment the integer value of a hash field by a specified amount.

`int64 redis_client::hincrby(const string&in key, const string&in field, int64 increment);`

## Arguments:
* const string&in key: the key of the hash.
* const string&in field: the field name.
* int64 increment: the amount to add.

## Returns:
int64: the new value of the field after incrementing.

## Remarks:
If the field does not exist, it is set to 0 before incrementing.
