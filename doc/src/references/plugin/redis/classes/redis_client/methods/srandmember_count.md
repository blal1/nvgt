# srandmember_count
Get multiple random members from a set without removing them.

`string[]@ redis_client::srandmember_count(const string&in key, int64 count);`

## Arguments:
* const string&in key: the key of the set.
* int64 count: the number of random members to return. If positive, returns distinct elements. If negative, may return duplicates.

## Returns:
string[]@: an array of random members.
