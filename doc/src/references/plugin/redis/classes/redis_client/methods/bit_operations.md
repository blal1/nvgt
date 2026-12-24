# Bit operations
These methods treat a string value as a row of bits, numbered from 0. This stores many yes or no values in little space, for example which of a million players have logged in today.

1. `bool redis_client::setbit(const string&in key, int64 offset, bool value);`
2. `bool redis_client::getbit(const string&in key, int64 offset);`
3. `int64 redis_client::bitcount(const string&in key, int64 start = -1, int64 end = -1);`
4. `int64 redis_client::bitop(const string&in operation, const string&in destkey, string[]@ keys);`
5. `int64 redis_client::bitpos(const string&in key, bool bit, int64 start = -1, int64 end = -1);`

## Arguments:
* const string&in key: the key that holds the bits.
* int64 offset (1, 2): the number of the bit.
* bool value (1): the new value of the bit.
* int64 start = -1, int64 end = -1 (3, 5): the first and last byte to look at, with 8 bits to each byte. If either of them is -1, the whole value is used.
* const string&in operation (4): `AND`, `OR`, `XOR` or `NOT`.
* const string&in destkey (4): the key to store the result in.
* string[]@ keys (4): the keys to combine. `NOT` takes exactly one.
* bool bit (5): the value to look for.

## Returns:
* setbit: the previous value of the bit.
* getbit: the value of the bit, false if it lies beyond the end.
* bitcount: how many bits are set.
* bitop: the length of the result in bytes.
* bitpos: the number of the first bit with the value, or -1 if there is none.

## Remarks:
In Redis itself, an end of -1 means the last byte. Here it means that no range is given at all, so to look at everything from a certain byte on, pass the number of the last byte as the end.

As setbit() returns the previous value, a result of false doesn't mean that it failed. Check `last_error` for that.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.setbit("logins:today", 5, true); // Player number 5 has logged in.
	r.setbit("logins:today", 12, true);
	println(r.getbit("logins:today", 5)); // true
	println(r.getbit("logins:today", 6)); // false
	println(r.bitcount("logins:today")); // 2
	println(r.bitpos("logins:today", true)); // 5
	r.del("logins:today");
	r.disconnect();
}
```
