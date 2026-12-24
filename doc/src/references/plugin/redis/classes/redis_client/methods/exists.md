# exists
Check if a key exists.

`bool redis_client::exists(const string&in key);`

## Arguments:
* const string&in key: the key to check.

## Returns:
bool: true if the key exists, false otherwise.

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
	println(r.exists("mykey"));      // Prints: true
	println(r.exists("nonexistent")); // Prints: false
	r.disconnect();
}
```
