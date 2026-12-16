# script_exists
Check if a script exists in the Redis script cache.

`bool redis_client::script_exists(const string&in sha1);`

## Arguments:
* const string&in sha1: the SHA1 hash to check.

## Returns:
bool: true if the script is cached, false otherwise.
