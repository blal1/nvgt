# setnx
Set the value of a key only if the key does not already exist.

`bool redis_client::setnx(const string&in key, const string&in value);`

## Arguments:
* const string&in key: the key to set.
* const string&in value: the value to store.

## Returns:
bool: true if the key was set (did not exist), false if the key already exists.

## Remarks:
SETNX is short for "SET if Not eXists". This can serve as a simple lock between several programs, but a lock made this way stays forever if the program that holds it crashes. For a lock that expires, use execute() with SET, the key, the value, NX, EX and a number of seconds.
