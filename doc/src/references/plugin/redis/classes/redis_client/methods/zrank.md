# zrank
Get the rank of a member in a sorted set (ascending order).

`int64 redis_client::zrank(const string&in key, const string&in member);`

## Arguments:
* const string&in key: the key of the sorted set.
* const string&in member: the member to look up.

## Returns:
int64: the rank (0-based index) of the member, or -1 if the member does not exist or the command failed.

## Remarks:
If the member does not exist, `last_error` isn't empty, although nothing is wrong.

Rank 0 is the member with the lowest score.
