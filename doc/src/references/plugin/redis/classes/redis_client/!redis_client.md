# redis_client
A comprehensive Redis client class that provides methods for all standard Redis operations including strings, lists, hashes, sets, sorted sets, pub/sub, transactions, Lua scripting, geospatial commands, HyperLogLog, and server management.

`redis_client@ redis_client();`

## Remarks:
The redis_client class maintains a connection to a Redis server and provides methods for executing Redis commands. Before calling any command methods, you must first configure the connection properties (host, port, password, database) and call `connect()`.

Most methods return values indicating success or the requested data. If a method fails, check the `last_error` property for details about what went wrong. Methods that operate on keys will return appropriate defaults (empty strings, 0, false) when the key doesn't exist or the operation fails.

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
* **HyperLogLog**: pfadd, pfcount, pfmerge
* **Server**: info, dbsize, flushdb, save, bgsave, etc.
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
