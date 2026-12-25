# multicast_ttl
How many networks a datagram to a multicast group can pass through, 1 by default.

`uint datagram_socket::multicast_ttl;`

## Remarks:
With 1, datagrams don't leave the local network. With 0, they don't leave the computer. The largest value is 255, anything above causes an exception.

The socket must be bound to an address first.
