# del
Delete a key.

`bool redis_client::del(const string&in key);`

## Arguments:
* const string&in key: the key to delete.

## Returns:
bool: true if the key was deleted, false if it did not exist.

## Example:
```nvgt
r.set("mykey", "myvalue");
println(r.del("mykey"));  // Prints: true
println(r.del("mykey"));  // Prints: false (already deleted)
```
