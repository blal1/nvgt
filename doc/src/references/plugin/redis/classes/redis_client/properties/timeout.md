# timeout
The connection timeout in milliseconds.

`int redis_client::timeout;`

## Remarks:
Defaults to 5000 milliseconds (5 seconds). Set this property before calling `connect()`. It only limits connecting, not how long a command may wait for its answer.
