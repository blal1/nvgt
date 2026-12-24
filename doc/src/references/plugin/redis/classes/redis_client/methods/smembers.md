# smembers
Get all members of a set.

`string[]@ redis_client::smembers(const string&in key);`

## Arguments:
* const string&in key: the key of the set.

## Returns:
string[]@: an array containing all members of the set.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.sadd("colors", "red");
	r.sadd("colors", "green");
	r.sadd("colors", "blue");
	string[]@ colors = r.smembers("colors");
	// colors contains ["red", "green", "blue"] (order may vary)
	r.disconnect();
}
```
