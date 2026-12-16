# srem
Remove a member from a set.

`int64 redis_client::srem(const string&in key, const string&in member);`

## Arguments:
* const string&in key: the key of the set.
* const string&in member: the member to remove.

## Returns:
int64: 1 if the member was removed, 0 if it was not in the set.
