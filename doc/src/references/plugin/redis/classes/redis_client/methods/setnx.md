# setnx
Set the value of a key only if the key does not already exist.

`bool redis_client::setnx(const string&in key, const string&in value);`

## Arguments:
* const string&in key: the key to set.
* const string&in value: the value to store.

## Returns:
bool: true if the key was set (did not exist), false if the key already exists.

## Remarks:
SETNX is short for "SET if Not eXists". This is useful for implementing locks.
