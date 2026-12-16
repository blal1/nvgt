# setex
Set the value and expiration time (in seconds) of a key.

`bool redis_client::setex(const string&in key, int64 seconds, const string&in value);`

## Arguments:
* const string&in key: the key to set.
* int64 seconds: the expiration time in seconds.
* const string&in value: the value to store.

## Returns:
bool: true if successful, false otherwise.

## Remarks:
This is an atomic operation equivalent to SET + EXPIRE.
