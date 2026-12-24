# decrby
Decrement the integer value of a key by a specified amount.

`int64 redis_client::decrby(const string&in key, int64 decrement);`

## Arguments:
* const string&in key: the key to decrement.
* int64 decrement: the amount to subtract.

## Returns:
int64: the new value after decrementing.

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
	println(r.decrby("score", 25));  // Prints: 75
	r.disconnect();
}
```
