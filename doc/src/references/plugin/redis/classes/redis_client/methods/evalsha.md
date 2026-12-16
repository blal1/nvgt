# evalsha
Execute a cached Lua script by its SHA1 hash.

`redis_value@ redis_client::evalsha(const string&in sha1, string[]@ keys = null, string[]@ args = null);`

## Arguments:
* const string&in sha1: the SHA1 hash of the script (from script_load).
* string[]@ keys = null: optional array of keys.
* string[]@ args = null: optional array of arguments.

## Returns:
redis_value@: the result of the script execution.

## Remarks:
Use script_load() to cache a script and get its SHA1 hash. This is more efficient than eval() for frequently used scripts.
