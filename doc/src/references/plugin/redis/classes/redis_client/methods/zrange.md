# zrange
Get a range of members from a sorted set by index (low to high score).

`string[]@ redis_client::zrange(const string&in key, int64 start, int64 stop, bool withscores = false);`

## Arguments:
* const string&in key: the key of the sorted set.
* int64 start: the starting index (0-based).
* int64 stop: the ending index (inclusive, negative values count from end).
* bool withscores = false: if true, scores are included in the result (interleaved: member1, score1, member2, score2, ...).

## Returns:
string[]@: an array of members (and optionally scores) in ascending order by score.
