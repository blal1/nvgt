# zrangebyscore
Get members from a sorted set by score range.

`string[]@ redis_client::zrangebyscore(const string&in key, double min, double max, bool withscores = false, int64 offset = -1, int64 count = -1);`

## Arguments:
* const string&in key: the key of the sorted set.
* double min: the minimum score.
* double max: the maximum score.
* bool withscores = false: if true, include scores in the result.
* int64 offset = -1: for pagination, skip this many elements. This only has an effect if both offset and count are 0 or more.
* int64 count = -1: for pagination, return at most this many elements.

## Returns:
string[]@: an array of members with scores in the specified range.
