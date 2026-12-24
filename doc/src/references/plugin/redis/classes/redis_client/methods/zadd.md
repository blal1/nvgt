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
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.zadd("leaderboard", 100.0, "Alice");
	r.zadd("leaderboard", 95.0, "Bob");
	r.zadd("leaderboard", 110.0, "Charlie");
	// Read the three best, with their scores.
	string[]@ best = r.zrevrange("leaderboard", 0, 2, true);
	for (uint i = 0; i + 1 < best.length(); i += 2) println((i / 2 + 1) + ". " + best[i] + " with " + best[i + 1]);
	r.disconnect();
}
```
