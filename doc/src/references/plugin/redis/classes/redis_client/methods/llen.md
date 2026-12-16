# llen
Get the length of a list.

`int64 redis_client::llen(const string&in key);`

## Arguments:
* const string&in key: the key of the list.

## Returns:
int64: the length of the list, or 0 if the key does not exist.
