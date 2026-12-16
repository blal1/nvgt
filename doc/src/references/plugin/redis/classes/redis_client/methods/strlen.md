# strlen
Get the length of the value stored at a key.

`int64 redis_client::strlen(const string&in key);`

## Arguments:
* const string&in key: the key to check.

## Returns:
int64: the length of the string, or 0 if the key does not exist.
