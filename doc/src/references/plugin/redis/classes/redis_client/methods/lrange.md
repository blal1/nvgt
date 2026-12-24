# lrange
Get a range of elements from a list.

`string[]@ redis_client::lrange(const string&in key, int64 start, int64 stop);`

## Arguments:
* const string&in key: the key of the list.
* int64 start: the starting index (0-based, negative values count from end).
* int64 stop: the ending index (inclusive, negative values count from end).

## Returns:
string[]@: an array of elements in the specified range.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.rpush("mylist", "a");
	r.rpush("mylist", "b");
	r.rpush("mylist", "c");
	string[]@ items = r.lrange("mylist", 0, -1);  // Get all elements
	// items contains ["a", "b", "c"]
	r.disconnect();
}
```
