# bind
Choose the local address and port to receive on.

`bool datagram_socket::bind(const socket_address&in address, bool reuse_address = false, bool IPv6_only = false);`

## Arguments:
* const socket_address&in address: the local address and port.
* bool reuse_address = false: whether several sockets can use the same address.
* bool IPv6_only = false: for an IPv6 address, whether to refuse IPv4 datagrams.

## Returns:
bool: true once the socket is bound. An exception is thrown if it can't be.

## Remarks:
A socket that isn't bound gets an address when it first sends something.
