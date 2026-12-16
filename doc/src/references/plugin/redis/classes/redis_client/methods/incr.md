# incr
Increment the integer value of a key by one.

`int64 redis_client::incr(const string&in key);`

## Arguments:
* const string&in key: the key to increment.

## Returns:
int64: the new value after incrementing.

## Remarks:
If the key does not exist, it is set to 0 before performing the operation. An error is returned if the key contains a value of the wrong type or contains a string that cannot be represented as an integer.

## Example:
```nvgt
r.set("counter", "10");
println(r.incr("counter"));  // Prints: 11
println(r.incr("counter"));  // Prints: 12
```
