# del
Delete a key.

`bool redis_client::del(const string&in key);`

## Arguments:
* const string&in key: the key to delete.

## Returns:
bool: true if the key was deleted, false if it did not exist.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("mykey", "myvalue");
	println(r.del("mykey"));  // Prints: true
	println(r.del("mykey"));  // Prints: false (already deleted)
	r.disconnect();
}
```
