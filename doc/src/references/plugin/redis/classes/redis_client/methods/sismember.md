# sismember
Check if a value is a member of a set.

`bool redis_client::sismember(const string&in key, const string&in member);`

## Arguments:
* const string&in key: the key of the set.
* const string&in member: the member to check.

## Returns:
bool: true if the member exists in the set, false otherwise.
