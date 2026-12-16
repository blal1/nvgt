# lset
Set the value of an element in a list by its index.

`bool redis_client::lset(const string&in key, int64 index, const string&in value);`

## Arguments:
* const string&in key: the key of the list.
* int64 index: the index of the element to set.
* const string&in value: the new value.

## Returns:
bool: true if successful, false if the index is out of range or the key does not exist.
