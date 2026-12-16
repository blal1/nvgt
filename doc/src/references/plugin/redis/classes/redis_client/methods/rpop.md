# rpop
Remove and return the last element of a list.

`string redis_client::rpop(const string&in key);`

## Arguments:
* const string&in key: the key of the list.

## Returns:
string: the removed element, or an empty string if the list is empty or does not exist.
