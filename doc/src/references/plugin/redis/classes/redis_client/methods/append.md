# append
Append a value to a key.

`int64 redis_client::append(const string&in key, const string&in value);`

## Arguments:
* const string&in key: the key to append to.
* const string&in value: the value to append.

## Returns:
int64: the length of the string after the append operation.

## Remarks:
If the key does not exist, it is created and set as an empty string before appending.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("message", "Hello");
	r.append("message", " World!");
	println(r.get("message"));  // Prints: Hello World!
	r.disconnect();
}
```
