# sadd
Add one or more members to a set.

1. `int64 redis_client::sadd(const string&in key, const string&in member);`
2. `int64 redis_client::sadd(const string&in key, string[]@ members);`

## Arguments:
* const string&in key: the key of the set.
* const string&in member (1): the member to add.
* string[]@ members (2): the members to add.

## Returns:
int64: the number of members that were added to the set (not including members already present).

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.sadd("tags", "nvgt");
	r.sadd("tags", "game");
	string[] more = {"audio", "accessible"};
	r.sadd("tags", more);
	r.disconnect();
}
```
