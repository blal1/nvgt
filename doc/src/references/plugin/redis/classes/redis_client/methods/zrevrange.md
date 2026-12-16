# zrevrange
Get a range of members from a sorted set by index (high to low score).

`string[]@ redis_client::zrevrange(const string&in key, int64 start, int64 stop, bool withscores = false);`

## Arguments:
* const string&in key: the key of the sorted set.
* int64 start: the starting index (0-based).
* int64 stop: the ending index (inclusive).
* bool withscores = false: if true, scores are included in the result.

## Returns:
string[]@: an array of members in descending order by score.
