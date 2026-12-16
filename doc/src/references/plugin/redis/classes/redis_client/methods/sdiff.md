# sdiff
Get the difference between the first set and all subsequent sets.

`string[]@ redis_client::sdiff(string[]@ keys);`

## Arguments:
* string[]@ keys: an array of set keys. The result contains members present in the first set but not in the others.

## Returns:
string[]@: an array containing members unique to the first set.
