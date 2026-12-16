# sinter
Get the intersection of multiple sets.

`string[]@ redis_client::sinter(string[]@ keys);`

## Arguments:
* string[]@ keys: an array of set keys to intersect.

## Returns:
string[]@: an array containing members that exist in all of the sets.
