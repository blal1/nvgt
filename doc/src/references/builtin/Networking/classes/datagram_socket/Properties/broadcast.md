# broadcast
Whether datagrams can be sent to every computer of the local network, false by default.

`bool datagram_socket::broadcast;`

## Remarks:
Set this to true before sending to a broadcast address, such as `socket_address("255.255.255.255", 5000)`. Otherwise the system refuses to send.
