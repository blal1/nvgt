# connect
Choose the only address to exchange datagrams with.

`void datagram_socket::connect(const socket_address&in address);`

## Arguments:
* const socket_address&in address: the address and port of the other end.

## Remarks:
Nothing is sent, and this doesn't tell whether anyone is there. Afterwards send_bytes() sends to that address, and datagrams from others are ignored.
