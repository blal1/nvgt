# sunion
Get the union of multiple sets.

`string[]@ redis_client::sunion(string[]@ keys);`

## Arguments:
* string[]@ keys: an array of set keys to union.

## Returns:
string[]@: an array containing all unique members present in any of the sets.
