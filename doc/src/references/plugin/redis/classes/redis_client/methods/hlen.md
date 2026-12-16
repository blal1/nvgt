# hlen
Get the number of fields in a hash.

`int64 redis_client::hlen(const string&in key);`

## Arguments:
* const string&in key: the key of the hash.

## Returns:
int64: the number of fields in the hash, or 0 if the hash does not exist.
