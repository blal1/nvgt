# password
The password to use for authentication with the Redis server.

`string password;`

## Remarks:
Leave empty if the Redis server does not require authentication. Set this property before calling `connect()`. The AUTH command is sent automatically after establishing a connection if a password is set.
