# multicast_loopback
Whether programs on this computer also receive what the socket sends to multicast groups, true by default.

`bool datagram_socket::multicast_loopback;`

## Remarks:
The socket must be bound to an address first.

On Windows this has to be set on the socket that receives rather than on the one that sends.
