# script_load
Load a Lua script into the Redis script cache.

`string redis_client::script_load(const string&in script);`

## Arguments:
* const string&in script: the Lua script to load.

## Returns:
string: the SHA1 hash of the script, which can be used with evalsha().
