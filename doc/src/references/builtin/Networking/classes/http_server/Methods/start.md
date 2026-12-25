# start
Begin to accept requests.

`bool http_server::start(const socket_address&in address, int max_connections = 64);`

## Arguments:
* const socket_address&in address: the local address and port to listen on. `socket_address("127.0.0.1", 8080)` only accepts programs on the same computer, `socket_address("0.0.0.0", 8080)` accepts anyone who can reach it. With the port 0 the system chooses a free one, which the address property then contains.
* int max_connections = 64: how many connections are handled at the same time, from 1 to 10000. Each one uses a thread. Further clients wait, and if there are too many of them, they are disconnected.

## Returns:
bool: true if the server runs, false if the address can't be used, for example because another program already listens on that port.

## Remarks:
If the server is already running, it is stopped first.

To use HTTPS, set the certificate property before.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
