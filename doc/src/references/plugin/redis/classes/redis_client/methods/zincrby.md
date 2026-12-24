# zincrby
Increment the score of a member in a sorted set.

`double redis_client::zincrby(const string&in key, double increment, const string&in member);`

## Arguments:
* const string&in key: the key of the sorted set.
* double increment: the amount to add to the score.
* const string&in member: the member to modify.

## Returns:
double: the new score of the member, or 0 if the command failed.

## Remarks:
If the member does not exist, it is added with the increment as its score.
