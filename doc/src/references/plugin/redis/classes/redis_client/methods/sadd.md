# sadd
Add one or more members to a set.

```nvgt
int64 redis_client::sadd(const string&in key, const string&in member);
int64 redis_client::sadd(const string&in key, string[]@ members);
```

## Arguments:
* const string&in key: the key of the set.
* const string&in member: the member to add (single member overload).
* string[]@ members: the members to add (multiple members overload).

## Returns:
int64: the number of members that were added to the set (not including members already present).

## Example:
```nvgt
r.sadd("tags", "nvgt");
r.sadd("tags", "game");
string[] more = {"audio", "accessible"};
r.sadd("tags", more);
```
