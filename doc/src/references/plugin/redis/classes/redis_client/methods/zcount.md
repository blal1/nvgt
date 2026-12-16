# zcount
Count members in a sorted set with scores within a given range.

`int64 redis_client::zcount(const string&in key, double min, double max);`

## Arguments:
* const string&in key: the key of the sorted set.
* double min: the minimum score (inclusive).
* double max: the maximum score (inclusive).

## Returns:
int64: the number of elements with scores in the specified range.
