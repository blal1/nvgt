# mget
Get the values of multiple keys.

`string[]@ redis_client::mget(string[]@ keys);`

## Arguments:
* string[]@ keys: an array of keys to retrieve.

## Returns:
string[]@: an array of values in the same order as the keys. Non-existent keys return empty strings.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("key1", "value1");
	r.set("key2", "value2");
	string[] keys = {"key1", "key2", "nonexistent"};
	string[]@ values = r.mget(keys);
	for (uint i = 0; i < values.length(); i++)
		println("values[" + i + "] = " + values[i]);
	r.disconnect();
}
```
