# is_connected
Whether the client is currently connected to the Redis server.

`const bool redis_client::is_connected;`

## Remarks:
This becomes true when `connect()` succeeds. If the connection breaks, it can stay true until a command fails, so check `last_error` after important commands rather than relying on this.
