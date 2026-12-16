# hdel
Delete a hash field.

`int64 redis_client::hdel(const string&in key, const string&in field);`

## Arguments:
* const string&in key: the key of the hash.
* const string&in field: the field name to delete.

## Returns:
int64: 1 if the field was deleted, 0 if the field did not exist.
