# send_to
Send a datagram to an address.

`int datagram_socket::send_to(const string&in data, const socket_address&in address, int flags = 0);`

## Arguments:
* const string&in data: the content of the datagram.
* const socket_address&in address: the address and port to send it to.
* int flags = 0: flags for the operating system's send function, usually 0.

## Returns:
int: the number of bytes sent, which doesn't mean that they arrive. An exception is thrown if the datagram can't be sent, for example because it is too large.
