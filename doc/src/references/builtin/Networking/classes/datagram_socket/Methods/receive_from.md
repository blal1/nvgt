# receive_from
Receive the next datagram.

`bool datagram_socket::receive_from(string&out data, socket_address&out address, const timespan&in timeout = 0);`

## Arguments:
* string&out data: receives the content of the datagram, which can be empty.
* socket_address&out address: receives the address of the sender.
* const timespan&in timeout = 0: the longest time to wait for a datagram, in microseconds, such as `2 * SECONDS`.

## Returns:
bool: true if a datagram was received, false if none arrived in time.

## Remarks:
Without a timeout this returns at once, so in the game loop call it until it returns false.
