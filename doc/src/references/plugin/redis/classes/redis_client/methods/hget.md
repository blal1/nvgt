# hget
Get the value of a hash field.

`string redis_client::hget(const string&in key, const string&in field);`

## Arguments:
* const string&in key: the key of the hash.
* const string&in field: the field name within the hash.

## Returns:
string: the value of the field, or an empty string if the field or hash does not exist.
