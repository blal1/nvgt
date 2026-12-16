# eval
Execute a Lua script on the Redis server.

`redis_value@ redis_client::eval(const string&in script, string[]@ keys = null, string[]@ args = null);`

## Arguments:
* const string&in script: the Lua script to execute.
* string[]@ keys = null: optional array of keys that the script will access (available as KEYS in Lua).
* string[]@ args = null: optional array of arguments (available as ARGV in Lua).

## Returns:
redis_value@: the result of the script execution.

## Example:
```nvgt
// Atomic increment with maximum
string script = "local val = redis.call('INCR', KEYS[1]) if val > tonumber(ARGV[1]) then redis.call('SET', KEYS[1], '0') return 0 end return val";
string[] k = {"counter"};
string[] a = {"100"};
redis_value@ result = r.eval(script, k, a);
println(result.get_integer());
```
