# lpop
Remove and return the first element of a list.

`string redis_client::lpop(const string&in key);`

## Arguments:
* const string&in key: the key of the list.

## Returns:
string: the removed element, or an empty string if the list is empty or does not exist.
