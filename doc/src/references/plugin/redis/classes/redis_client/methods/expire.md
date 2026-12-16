# expire
Set a timeout on a key.

`bool redis_client::expire(const string&in key, int64 seconds);`

## Arguments:
* const string&in key: the key to set the timeout on.
* int64 seconds: the timeout duration in seconds.

## Returns:
bool: true if the timeout was set, false if the key does not exist.

## Remarks:
After the timeout expires, the key will be automatically deleted.
