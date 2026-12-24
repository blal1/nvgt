# ttl
Get the remaining time to live of a key with a timeout.

`int64 redis_client::ttl(const string&in key);`

## Arguments:
* const string&in key: the key to check.

## Returns:
int64: the TTL in seconds, -1 if the key exists but has no associated expire, -2 if the key does not exist or the command failed.

## Remarks:
To tell a key that doesn't exist from a failure, such as a lost connection, check whether `last_error` is empty.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("temp", "value");
	r.expire("temp", 60);
	println(r.ttl("temp"));  // Prints a value <= 60
	r.disconnect();
}
```
