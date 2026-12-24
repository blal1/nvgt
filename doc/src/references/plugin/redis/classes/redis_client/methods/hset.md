# hset
Set the value of a hash field.

`bool redis_client::hset(const string&in key, const string&in field, const string&in value);`

## Arguments:
* const string&in key: the key of the hash.
* const string&in field: the field name within the hash.
* const string&in value: the value to set.

## Returns:
bool: true if the command was sent, false if there is no connection.

## Remarks:
If the hash does not exist, a new hash is created. If the field already exists, its value is overwritten.

The result is currently true even if the server refuses the command, for example because the key holds something other than a hash. Check whether `last_error` is empty to be sure.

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
	r.hset("user:1", "email", "alice@example.com");
	r.hset("user:1", "score", "100");
	r.disconnect();
}
```
