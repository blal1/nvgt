# HyperLogLog methods
These methods estimate how many different elements have been added to a key, without storing the elements themselves.

1. `bool redis_client::pfadd(const string&in key, const string&in element);`
2. `bool redis_client::pfadd(const string&in key, string[]@ elements);`
3. `int64 redis_client::pfcount(const string&in key);`
4. `int64 redis_client::pfcount(string[]@ keys);`
5. `bool redis_client::pfmerge(const string&in destkey, string[]@ sourcekeys);`

## Arguments:
* const string&in key (1, 2, 3): the key to add to or to count.
* const string&in element (1): the element to add.
* string[]@ elements (2): the elements to add.
* string[]@ keys (4): several keys to count together. An element that is in more than one of them counts once.
* const string&in destkey (5): the key to store the combination in.
* string[]@ sourcekeys (5): the keys to combine.

## Returns:
* pfadd: true if this has changed the estimate, false if it hasn't or the command failed.
* pfcount: the estimated number of different elements.
* pfmerge: true if successful.

## Remarks:
Each key takes at most about 12 kilobytes, however many elements are added. In return the count is only approximate, usually wrong by less than one percent, and the elements can't be listed. If you need them, use a set with sadd() and scard().

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.pfadd("visitors:monday", "Sam");
	string[] others = {"Alice", "Bob", "Sam"};
	r.pfadd("visitors:monday", others);
	println(r.pfcount("visitors:monday")); // 3
	r.pfadd("visitors:tuesday", "Charlie");
	string[] days = {"visitors:monday", "visitors:tuesday"};
	println(r.pfcount(days)); // 4
	r.del("visitors:monday");
	r.del("visitors:tuesday");
	r.disconnect();
}
```
