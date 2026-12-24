# receive_bytes
Receive data from the socket.

1. `string stream_socket::receive_bytes(int length, int flags = 0);`
2. `string stream_socket::receive_bytes();`
3. `string stream_socket::receive_bytes(int flags, const timespan&in timeout);`

## Arguments:
* int length (1): the most bytes to receive.
* int flags = 0 (1), int flags (3): flags for the operating system's receive function, usually 0.
* const timespan&in timeout (3): the longest time to wait for data to arrive, in microseconds, such as `2 * SECONDS`. The second overload waits for a tenth of a second.

## Returns:
string: the data received, or an empty string if the other end has shut down the connection, if the socket is non-blocking and there is nothing to read, or, for the second and third overloads, if nothing arrived within the timeout.

## Remarks:
The first overload blocks until some data arrives, which may be less than length, unless the socket is non-blocking. If it has a receive_timeout, an exception is thrown when nothing arrives in time. The others receive however much data is available, waiting at most timeout for some to arrive.

Data sent through a stream socket arrives in order but isn't divided into messages, so a single send may arrive across several receives or several sends in one. Games usually prefix each message with its length.
