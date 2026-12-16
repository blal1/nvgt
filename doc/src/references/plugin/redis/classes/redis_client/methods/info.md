# info
Get information and statistics about the Redis server.

`string redis_client::info(const string&in section = "");`

## Arguments:
* const string&in section = "": optional section to retrieve ("server", "clients", "memory", "stats", "replication", "cpu", "keyspace", etc.). If empty, returns all sections.

## Returns:
string: the server information as a formatted string.
