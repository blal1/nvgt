# incrby
Increment the integer value of a key by a specified amount.

`int64 redis_client::incrby(const string&in key, int64 increment);`

## Arguments:
* const string&in key: the key to increment.
* int64 increment: the amount to add.

## Returns:
int64: the new value after incrementing.

## Remarks:
If the key does not exist, it is set to 0 before performing the operation. If the value isn't an integer, the returned number is meaningless and `last_error` holds the reason.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("score", "100");
	println(r.incrby("score", 50));  // Prints: 150
	println(r.incrby("score", -25)); // Prints: 125
	r.disconnect();
}
```
