# setrange
Overwrite part of a string at a key starting at the specified offset.

`int64 redis_client::setrange(const string&in key, int64 offset, const string&in value);`

## Arguments:
* const string&in key: the key to modify.
* int64 offset: the offset at which to start writing.
* const string&in value: the value to write.

## Returns:
int64: the length of the string after the modification.
