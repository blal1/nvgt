# scard
Get the number of members in a set.

`int64 redis_client::scard(const string&in key);`

## Arguments:
* const string&in key: the key of the set.

## Returns:
int64: the cardinality (number of elements) of the set, or 0 if the key does not exist.
