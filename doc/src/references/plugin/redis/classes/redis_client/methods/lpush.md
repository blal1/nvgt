# lpush
Insert a value at the head of a list.

`int64 redis_client::lpush(const string&in key, const string&in value);`

## Arguments:
* const string&in key: the key of the list.
* const string&in value: the value to insert.

## Returns:
int64: the length of the list after the push operation.

## Remarks:
If the key does not exist, a new list is created. If the key exists but is not a list, an error is returned.
