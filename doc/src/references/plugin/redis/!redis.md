# redis
The redis plugin connects scripts to a Redis server. Redis is a database that keeps its data in memory. It stores values under names, called keys, and a value can be a string, a list, a hash of names and values, a set, or a set sorted by score. Several programs can share one Redis server, which makes it useful for the server of an online game, for example for sessions, high scores, or messages between several game servers.

The plugin doesn't contain a Redis server. That is a separate program, which must be installed and running. The descriptions in this section cover what the methods do. For the details of a command, see the documentation of Redis itself, where each command has the same name as the method.

To activate it, add the following line to your script:

`#pragma plugin redis`

A compiled game that uses the plugin will ship with the plugin's library (redis.dll on Windows, libredis.so on Linux, etc.). See the section about shared libraries in the documentation on compiling your project for distribution if in doubt of what might get distributed with a game.

The plugin adds these to the script engine:
* The `redis_client` class for all Redis operations (strings, lists, hashes, sets, sorted sets, pub/sub, transactions, scripting, geospatial, HyperLogLog, etc.)
* The `redis_value` class for handling complex Redis responses
* The `blocking_redis_subscriber` class for subscribing to pub/sub channels in a background thread
* The `redis_type` enum for identifying Redis value types

## Requirements
The plugin has one library and works on all platforms except iOS, though it is meant for servers.

The methods of `redis_client` wait for the answer of the server, at most as long as the `timeout` property says. There is nothing to call in a loop. Use one client per thread, because an object isn't protected against use by two threads at once. Only the `blocking_redis_subscriber` works in the background, with its own connection and thread.

The plugin uses the POCO libraries, which are under the Boost Software License. It doesn't require you to mention them in a compiled program. The PCRE2 library that it also contains does. Its notice is in the file 3rd_party_licenses.html that comes with NVGT.

## Security
Only use this plugin in programs that run on your own computers, such as the server of a game. Never put it into a client that you give to players. The client would have to contain the address and password of the database, which anybody can extract, and could then read and change everything in it. Let the clients talk to your server, and let the server check each request and talk to Redis.

The connection isn't encrypted. If Redis runs on another computer than your program, connect them through a private network or an encrypted tunnel, and never open the port of Redis to the internet.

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
