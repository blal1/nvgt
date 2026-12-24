# redis_client
A connection to a Redis server, with a method for each of the common Redis commands.

`redis_client@ redis_client();`

## Remarks:
Call `connect()` before anything else. Every method blocks the script until the server has answered. With a Redis server on the same computer this normally takes very little time, but avoid calling it often from a game loop if the server is far away.

### Finding out whether a command failed
The methods don't throw exceptions. The `last_error` property is an empty string after a command that succeeded, and otherwise holds the reason. Look at it whenever the return value isn't clear by itself:
* An empty string can mean that the key doesn't exist, that its value is empty, or that the command failed.
* Methods that return an int64, such as `incr()`, return 0 if there is no connection or if the server refuses the command, for example because the key holds a list rather than a number. The exceptions are ttl(), which returns -2, and zrank(), zrevrank() and bitpos(), which return -1. As these can be real results too, check `last_error` to find out whether the command failed.

If the connection has been lost, `is_connected` may still be true until the next command fails. Call `connect()` again to restore it.

### Values
All values are strings, which may contain any bytes. Numbers are stored as their text. Redis has no idea of who may do what in your game, so check data that comes from players before storing it, and keep the names that players choose apart from other keys with a fixed beginning, such as `player:`.

The client supports:
* **String operations**: get, set, incr, decr, append, etc.
* **Key operations**: exists, del, expire, ttl, keys, type, etc.
* **List operations**: lpush, rpush, lpop, rpop, lrange, etc.
* **Hash operations**: hset, hget, hgetall, hkeys, hvals, etc.
* **Set operations**: sadd, srem, smembers, sinter, sunion, etc.
* **Sorted set operations**: zadd, zrange, zrank, zscore, etc.
* **Pub/Sub**: publish (for subscribing, use blocking_redis_subscriber)
* **Transactions**: multi, exec, discard, watch, unwatch
* **Lua scripting**: eval, evalsha, script_load, script_exists
* **Geospatial**: geoadd, geodist, georadius, etc.
* **Bits**: setbit, getbit, bitcount, etc.
* **HyperLogLog**: pfadd, pfcount, pfmerge
* **Server**: info, dbsize, flushdb, save, bgsave, config_get, client_list, acl_list, etc.
* **Pipelining**: pipeline_begin, pipeline_add, pipeline_execute
* **Generic**: execute for any Redis command

## Example:
```nvgt
#pragma plugin redis
void main() {
	redis_client@ r = redis_client();
	r.host = "localhost";
	r.port = 6379;
	if (!r.connect()) {
		println("Connection failed: " + r.last_error);
		return;
	}
	// Test connection
	println(r.ping()); // Should print "PONG"
	// Store and retrieve a value
	r.set("test_key", "test_value");
	println(r.get("test_key")); // Should print "test_value"
	r.del("test_key");
	r.disconnect();
}
```
