# zscore
Get the score of a member in a sorted set.

`double redis_client::zscore(const string&in key, const string&in member);`

## Arguments:
* const string&in key: the key of the sorted set.
* const string&in member: the member to look up.

## Returns:
double: the score of the member, or 0.0 if the member does not exist or the command failed.

## Remarks:
A member can really have a score of 0. Use zrank() to find out whether it exists.
