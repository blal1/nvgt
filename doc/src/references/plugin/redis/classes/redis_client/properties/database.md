# database
The Redis database index to use.

`int redis_client::database;`

## Remarks:
Redis supports multiple databases, numbered from 0 to 15 by default. The default database is 0. Set this property before calling `connect()` to automatically SELECT that database after connection, or use the `select()` method to change databases after connecting. Setting this property while connected has no effect until the next `connect()`.
