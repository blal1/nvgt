# hsetnx
Set the value of a hash field only if the field does not exist.

`bool redis_client::hsetnx(const string&in key, const string&in field, const string&in value);`

## Arguments:
* const string&in key: the key of the hash.
* const string&in field: the field name.
* const string&in value: the value to set.

## Returns:
bool: true if the field was set (did not exist), false if the field already exists.
