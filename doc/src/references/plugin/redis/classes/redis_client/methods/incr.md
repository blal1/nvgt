# incr
Increment the integer value of a key by one.

`int64 redis_client::incr(const string&in key);`

## Arguments:
* const string&in key: the key to increment.

## Returns:
int64: the new value after incrementing.

## Remarks:
If the key does not exist, it is set to 0 before performing the operation. If the value isn't an integer the command fails. The returned number is then meaningless, and `last_error` holds the reason.

The server does this in one step. If several programs increase the same counter at once none of the changes gets lost, as could happen with get() followed by set(). This also makes it a simple way of handing out unique numbers.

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
	println(r.incr("counter"));  // Prints: 11
	println(r.incr("counter"));  // Prints: 12
	r.disconnect();
}
```
