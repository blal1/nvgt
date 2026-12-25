# multicast_interface
The network interface that datagrams to multicast groups are sent through.

`spec::ip_address datagram_socket::multicast_interface;`

## Remarks:
This can only be set. It is a local address of the interface, which for IPv6 must be link-local and contain its scope, such as fe80::1%3. Set `spec::ip_address()` to let the system choose.

The socket must be bound to an address first.
