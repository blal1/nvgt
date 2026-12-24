# eval
Execute a Lua script on the Redis server.

`redis_value@ redis_client::eval(const string&in script, string[]@ keys = null, string[]@ args = null);`

## Arguments:
* const string&in script: the Lua script to execute.
* string[]@ keys = null: optional array of keys that the script will access (available as KEYS in Lua).
* string[]@ args = null: optional array of arguments (available as ARGV in Lua).

## Returns:
redis_value@: the result of the script, or null if it could not be sent.

## Remarks:
The result is null if there is no connection or it was lost. If the script itself fails, the result isn't null, but its is_error property is true and get_string() gives the message.

The server runs a script as a single step, so no other client can change anything in the middle of it.

Never build a script out of text that comes from a player. Pass such text through the args array instead.

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	// Atomic increment with maximum
	string script = "local val = redis.call('INCR', KEYS[1]) if val > tonumber(ARGV[1]) then redis.call('SET', KEYS[1], '0') return 0 end return val";
	string[] k = {"counter"};
	string[] a = {"100"};
	redis_value@ result = r.eval(script, k, a);
	if (result is null) println("Failed: " + r.last_error);
	else if (result.is_error) println("The script failed: " + result.get_string());
	else println(result.get_integer());
	r.disconnect();
}
```
