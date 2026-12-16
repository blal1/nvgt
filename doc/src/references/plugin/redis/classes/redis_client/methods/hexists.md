# hexists
Check if a hash field exists.

`bool redis_client::hexists(const string&in key, const string&in field);`

## Arguments:
* const string&in key: the key of the hash.
* const string&in field: the field name to check.

## Returns:
bool: true if the field exists, false otherwise.
