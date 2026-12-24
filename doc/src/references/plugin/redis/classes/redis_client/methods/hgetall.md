# hgetall
Get all fields and values in a hash.

`dictionary@ redis_client::hgetall(const string&in key);`

## Arguments:
* const string&in key: the key of the hash.

## Returns:
dictionary@: a dictionary containing all field-value pairs from the hash.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.hset("user:1", "name", "Alice");
	r.hset("user:1", "score", "100");
	dictionary@ user = r.hgetall("user:1");
	string name, score;
	user.get("name", name);
	user.get("score", score);
	println(name + ": " + score);  // Prints: Alice: 100
	r.disconnect();
}
```
