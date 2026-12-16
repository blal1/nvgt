# spop
Remove and return a random member from a set.

`string redis_client::spop(const string&in key);`

## Arguments:
* const string&in key: the key of the set.

## Returns:
string: the removed member, or an empty string if the set is empty.
