# zadd
Add a member to a sorted set with a score.

`int64 redis_client::zadd(const string&in key, double score, const string&in member);`

## Arguments:
* const string&in key: the key of the sorted set.
* double score: the score to associate with the member.
* const string&in member: the member to add.

## Returns:
int64: the number of elements added to the sorted set (0 if the member was already present and score was updated).

## Example:
```nvgt
r.zadd("leaderboard", 100.0, "Alice");
r.zadd("leaderboard", 95.0, "Bob");
r.zadd("leaderboard", 110.0, "Charlie");
```
