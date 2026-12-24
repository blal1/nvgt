# send_bytes
Send a datagram to the address given to connect().

`int datagram_socket::send_bytes(const string&in data, int flags = 0);`

## Arguments:
* const string&in data: the content of the datagram.
* int flags = 0: flags for the operating system's send function, usually 0.

## Returns:
int: the number of bytes sent. An exception is thrown if the datagram can't be sent, for example because it is too large.
