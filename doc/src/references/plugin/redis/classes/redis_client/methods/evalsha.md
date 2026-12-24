# evalsha
Execute a cached Lua script by its SHA1 hash.

`redis_value@ redis_client::evalsha(const string&in sha1, string[]@ keys = null, string[]@ args = null);`

## Arguments:
* const string&in sha1: the SHA1 hash of the script (from script_load).
* string[]@ keys = null: optional array of keys.
* string[]@ args = null: optional array of arguments.

## Returns:
redis_value@: the result of the script, or null if it could not be sent.

## Remarks:
Use script_load() to cache a script and get its SHA1 hash. As only the hash is sent rather than the whole script, this saves traffic with scripts that are used often.

If the server doesn't know the script, for example because it was restarted, the result is an error whose message begins with NOSCRIPT. Load the script again in that case. Otherwise the result is like that of eval().

## Example:
```NVGT
#pragma plugin redis
void main() {
	redis_client r;
	if (!r.connect("localhost", 6379)) {
		println("Could not connect: " + r.last_error);
		return;
	}
	string sha1 = r.script_load("return tonumber(ARGV[1]) * 2");
	string[] no_keys, args = {"21"};
	redis_value@ result = r.evalsha(sha1, no_keys, args);
	if (result is null) println("Failed: " + r.last_error);
	else if (result.is_error) println("The script failed: " + result.get_string());
	else println(result.get_integer()); // 42
	r.disconnect();
}
```
