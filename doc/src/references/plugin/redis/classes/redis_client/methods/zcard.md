# zcard
Get the number of members in a sorted set.

`int64 redis_client::zcard(const string&in key);`

## Arguments:
* const string&in key: the key of the sorted set.

## Returns:
int64: the cardinality of the sorted set, or 0 if the key does not exist.
