# set
Set the value of a key.

`bool redis_client::set(const string&in key, const string&in value, int64 expire_seconds = 0);`

## Arguments:
* const string&in key: the key to set.
* const string&in value: the value to store.
* int64 expire_seconds = 0: optional expiration time in seconds. If 0 or negative, the key does not expire.

## Returns:
bool: true if the operation was successful, false otherwise.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("name", "Sam");                    // Key with no expiration
	r.set("session", "abc123", 3600);        // Expires in 1 hour
	r.disconnect();
}
```
