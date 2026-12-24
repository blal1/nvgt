# listen
Begin to wait for connections, after bind().

`void server_socket::listen(int backlog = 64);`

## Arguments:
* int backlog = 64: how many connections can wait until they are accepted. The system may use a lower number.
