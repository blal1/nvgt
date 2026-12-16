# psetex
Set the value and expiration time (in milliseconds) of a key.

`bool redis_client::psetex(const string&in key, int64 milliseconds, const string&in value);`

## Arguments:
* const string&in key: the key to set.
* int64 milliseconds: the expiration time in milliseconds.
* const string&in value: the value to store.

## Returns:
bool: true if successful, false otherwise.
