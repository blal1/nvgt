# zrevrank
Get the rank of a member in a sorted set (descending order).

`int64 redis_client::zrevrank(const string&in key, const string&in member);`

## Arguments:
* const string&in key: the key of the sorted set.
* const string&in member: the member to look up.

## Returns:
int64: the rank (0-based index) of the member with highest score being 0, or -1 if the member does not exist or the command failed.

## Remarks:
For a table of high scores, the place of a player is this value plus 1. If the member does not exist, `last_error` isn't empty, although nothing is wrong.
