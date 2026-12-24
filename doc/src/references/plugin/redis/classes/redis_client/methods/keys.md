# keys
Find all keys matching a pattern.

`string[]@ redis_client::keys(const string&in pattern);`

## Arguments:
* const string&in pattern: the pattern to match. Supports glob-style patterns:
	* `*` matches any sequence of characters
	* `?` matches any single character
	* `[abc]` matches any character in the brackets

## Returns:
string[]@: an array of matching key names.

## Remarks:
The server looks at every key and does nothing else in the meantime, so this can hold up everybody who uses it if there are many keys. Use scan() in that case.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("user:1", "Alice");
	r.set("user:2", "Bob");
	r.set("admin:1", "Charlie");
	string[]@ users = r.keys("user:*");  // user:1 and user:2, in any order.
	r.disconnect();
}
```
