# srandmember
Get a random member from a set without removing it.

`string redis_client::srandmember(const string&in key);`

## Arguments:
* const string&in key: the key of the set.

## Returns:
string: a random member from the set, or an empty string if the set is empty.
