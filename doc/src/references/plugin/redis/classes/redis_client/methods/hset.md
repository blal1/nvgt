# hset
Set the value of a hash field.

`bool redis_client::hset(const string&in key, const string&in field, const string&in value);`

## Arguments:
* const string&in key: the key of the hash.
* const string&in field: the field name within the hash.
* const string&in value: the value to set.

## Returns:
bool: true if the field was set, whether it is new or existed already, false if there is no connection or the server refused the command. In that case `last_error` holds the reason.

## Remarks:
If the hash does not exist, a new hash is created. If the field already exists, its value is overwritten.

The server refuses the command if the key holds something other than a hash, for example.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	if (!r.hset("user:1", "name", "Alice")) println("Could not store the name: " + r.last_error);
	r.hset("user:1", "email", "alice@example.com");
	r.hset("user:1", "score", "100");
	r.disconnect();
}
```
