# password
The password to use for authentication with the Redis server.

`string redis_client::password;`

## Remarks:
Leave empty if the Redis server does not require authentication. Set this property before calling `connect()`. The AUTH command is sent automatically after establishing a connection if a password is set.

The password is sent without encryption. Don't write it into a script that is published, but read it from a file or an environment variable.
