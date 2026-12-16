# hset
Set the value of a hash field.

`bool redis_client::hset(const string&in key, const string&in field, const string&in value);`

## Arguments:
* const string&in key: the key of the hash.
* const string&in field: the field name within the hash.
* const string&in value: the value to set.

## Returns:
bool: true if successful.

## Remarks:
If the hash does not exist, a new hash is created. If the field already exists, its value is overwritten.

## Example:
```nvgt
r.hset("user:1", "name", "Alice");
r.hset("user:1", "email", "alice@example.com");
r.hset("user:1", "score", "100");
```
