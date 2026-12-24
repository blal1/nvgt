# Copying keys
Turn the value of a key into a string and back, or send it to another Redis server.

1. `string redis_client::dump(const string&in key);`
2. `bool redis_client::restore(const string&in key, int64 ttl, const string&in serialized, bool replace = false);`
3. `bool redis_client::migrate(const string&in host, int port, const string&in key, int destination_db, int timeout_ms, bool copy = false, bool replace = false);`

## Arguments:
* const string&in key: the key to read, create or send.
* int64 ttl (2): after how many milliseconds the key expires, or 0 for never.
* const string&in serialized (2): a string that dump() returned.
* bool replace = false (2, 3): whether to overwrite the key if it already exists at the destination. If false, the command fails in that case.
* const string&in host, int port (3): the address of the other server, as seen from the Redis server.
* int destination_db (3): the number of the database on the other server.
* int timeout_ms (3): how many milliseconds the transfer may stand still.
* bool copy = false (3): whether to keep the key on this server. If false it is moved.

## Returns:
* dump: the value in the internal format of Redis, or an empty string if the key doesn't exist or the command failed.
* restore, migrate: true if successful. migrate() returns false if the key doesn't exist.

## Remarks:
The string that dump() returns contains arbitrary bytes, so write it to a file in binary mode. It can only be restored by a Redis server whose version is able to read it, which in general means the same version or a newer one. It doesn't include the time at which the key expires.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	r.set("original", "some value");
	string data = r.dump("original");
	if (r.restore("duplicate", 0, data, true)) println(r.get("duplicate")); // some value
	else println("Error: " + r.last_error);
	r.del("original");
	r.del("duplicate");
	r.disconnect();
}
```
