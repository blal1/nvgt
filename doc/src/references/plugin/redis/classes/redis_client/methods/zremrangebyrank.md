# zremrangebyrank
Remove members from a sorted set by rank range.

`int64 redis_client::zremrangebyrank(const string&in key, int64 start, int64 stop);`

## Arguments:
* const string&in key: the key of the sorted set.
* int64 start: the starting rank.
* int64 stop: the ending rank (inclusive).

## Returns:
int64: the number of members removed.
