# accept
Accept the next connection.

`stream_socket@ server_socket::accept(const timespan&in timeout = 0);`

## Arguments:
* const timespan&in timeout = 0: the longest time to wait for a connection, in microseconds, such as `2 * SECONDS`.

## Returns:
stream_socket@: the connection, or null if nobody connected in time.

## Remarks:
Without a timeout this returns at once, so it can be called in the game loop. If the server has a certificate, this also sets up the encryption of new connections and only returns those where this is complete, see the certificate property. The peer_address property of the returned socket tells who connected.
