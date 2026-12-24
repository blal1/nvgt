# bind
Choose the local address and port to listen on.

`bool server_socket::bind(const socket_address&in address, bool reuse_address = false, bool IPv6_only = false);`

## Arguments:
* const socket_address&in address: the local address and port.
* bool reuse_address = false: whether the address can be used even though recent connections still occupy it. On Windows this also lets several programs listen on the same port, so leave it off there.
* bool IPv6_only = false: for an IPv6 address, whether to refuse IPv4 connections.

## Returns:
bool: true once the socket is bound. An exception is thrown if it can't be.

## Remarks:
This and listen() are only needed for a server_socket that was created without an address.
