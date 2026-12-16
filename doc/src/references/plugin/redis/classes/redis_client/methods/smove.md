# smove
Move a member from one set to another.

`bool redis_client::smove(const string&in source, const string&in destination, const string&in member);`

## Arguments:
* const string&in source: the key of the source set.
* const string&in destination: the key of the destination set.
* const string&in member: the member to move.

## Returns:
bool: true if the member was moved, false if the member was not in the source set.
