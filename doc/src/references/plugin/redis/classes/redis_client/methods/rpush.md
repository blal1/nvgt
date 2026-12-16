# rpush
Insert a value at the tail of a list.

`int64 redis_client::rpush(const string&in key, const string&in value);`

## Arguments:
* const string&in key: the key of the list.
* const string&in value: the value to insert.

## Returns:
int64: the length of the list after the push operation.
