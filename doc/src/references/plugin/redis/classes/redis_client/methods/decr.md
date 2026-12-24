# decr
Decrement the integer value of a key by one.

`int64 redis_client::decr(const string&in key);`

## Arguments:
* const string&in key: the key to decrement.

## Returns:
int64: the new value after decrementing.

## Remarks:
If the key does not exist, it is set to 0 before performing the operation. If the value isn't an integer the command fails. The returned number is then meaningless, and `last_error` holds the reason.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("counter", "10");
	println(r.decr("counter"));  // Prints: 9
	println(r.decr("counter"));  // Prints: 8
	r.disconnect();
}
```
