# timeout
How many milliseconds to wait for the server to respond before giving up.

`int smtp_client::timeout;`

## Remarks:
This defaults to 30000, 30 seconds. It is applied once connect() has succeeded, so it limits logging in and sending messages, but not connecting itself. Set it before calling connect().
