# zremrangebyscore
Remove members from a sorted set by score range.

`int64 redis_client::zremrangebyscore(const string&in key, double min, double max);`

## Arguments:
* const string&in key: the key of the sorted set.
* double min: the minimum score.
* double max: the maximum score.

## Returns:
int64: the number of members removed.
