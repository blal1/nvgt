# lindex
Get an element from a list by its index.

`string redis_client::lindex(const string&in key, int64 index);`

## Arguments:
* const string&in key: the key of the list.
* int64 index: the index of the element (0-based, negative values count from end).

## Returns:
string: the element at the specified index, or an empty string if out of range.
