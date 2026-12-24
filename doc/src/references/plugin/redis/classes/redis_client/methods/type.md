# type
Get the data type of the value stored at a key.

`string redis_client::type(const string&in key);`

## Arguments:
* const string&in key: the key to check.

## Returns:
string: the type of the key ("string", "list", "set", "zset", "hash", "stream"), or "none" if the key does not exist.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("mystring", "hello");
	r.lpush("mylist", "world");
	println(r.type("mystring")); // Prints: string
	println(r.type("mylist"));   // Prints: list
	r.disconnect();
}
```
