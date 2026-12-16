# lrem
Remove elements from a list.

`int64 redis_client::lrem(const string&in key, int64 count, const string&in value);`

## Arguments:
* const string&in key: the key of the list.
* int64 count: the number of elements to remove. If positive, removes from head to tail. If negative, removes from tail to head. If 0, removes all occurrences.
* const string&in value: the value to remove.

## Returns:
int64: the number of elements removed.
