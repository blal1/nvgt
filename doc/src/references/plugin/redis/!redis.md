# redis
The redis plugin provides a client wrapper for Redis, the popular in-memory data structure store. It allows NVGT scripts to connect to a Redis server and perform operations such as setting/getting values, working with lists, sets, hashes, sorted sets, pub/sub messaging, transactions, Lua scripting, and more.

This plugin uses the Poco::Redis library internally and exposes a comprehensive set of Redis commands through two main classes: `redis_client` for general Redis operations, and `blocking_redis_subscriber` for subscribing to pub/sub channels.

To activate it, add the following line to your script:

`#pragma plugin redis`

A compiled game that uses the plugin will ship with the plugin's library (redis.dll on Windows, libredis.so on Linux, etc.). See the section about shared libraries in the documentation on compiling your project for distribution if in doubt of what might get distributed with a game.

The plugin adds these to the script engine:
* The `redis_client` class for all Redis operations (strings, lists, hashes, sets, sorted sets, pub/sub, transactions, scripting, geospatial, HyperLogLog, etc.)
* The `redis_value` class for handling complex Redis responses
* The `blocking_redis_subscriber` class for subscribing to pub/sub channels in a background thread
* The `redis_type` enum for identifying Redis value types

## Example:
```nvgt
#pragma plugin redis
void main() {
	redis_client@ r = redis_client();
	r.host = "localhost";
	r.port = 6379;
	r.timeout = 5000; // 5 seconds
	if (!r.connect()) {
		println("Failed to connect: " + r.last_error);
		return;
	}
	println("Connected! Ping: " + r.ping());
	// String operations
	r.set("greeting", "Hello from NVGT!", 60); // expires in 60 seconds
	println("greeting = " + r.get("greeting"));
	// Counter operations
	r.set("counter", "0");
	println("After incr: " + r.incr("counter"));
	println("After incrby 10: " + r.incrby("counter", 10));
	// List operations
	r.lpush("mylist", "first");
	r.rpush("mylist", "last");
	string[]@ items = r.lrange("mylist", 0, -1);
	println("List contents:");
	for (uint i = 0; i < items.length(); i++)
		println("  " + items[i]);
	// Hash operations
	r.hset("user:1", "name", "Sam");
	r.hset("user:1", "score", "100");
	dictionary@ user = r.hgetall("user:1");
	string name;
	user.get("name", name);
	println("User name: " + name);
	// Key existence and TTL
	println("Key exists: " + r.exists("greeting"));
	println("TTL: " + r.ttl("greeting") + " seconds");
	// Clean up
	r.del("greeting");
	r.del("counter");
	r.del("mylist");
	r.del("user:1");
	r.disconnect();
	println("Done!");
}
```
