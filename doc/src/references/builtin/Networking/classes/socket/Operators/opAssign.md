# opAssign
Make this object refer to the socket of another one, with the `=` operator.

1. `socket& socket::opAssign(const socket&in socket);`
2. `stream_socket& stream_socket::opAssign(const socket&in sock);`
3. `stream_socket& stream_socket::opAssign(const stream_socket&in socket);`
4. `web_socket& web_socket::opAssign(const socket&in sock);`
5. `web_socket& web_socket::opAssign(const web_socket&in socket);`

## Arguments:
* const socket&in socket (1), const socket&in sock (2, 4), const stream_socket&in socket (3), const web_socket&in socket (5): the socket to refer to.

## Returns:
A reference to this object.

## Remarks:
The connection is not copied. Both objects use the same one, which closes when the last of them is destroyed or when close() is called on either. The socket that this object used before is released.

Forms 2 and 4 are for a socket object that you know to be a stream_socket or a web_socket. An exception is thrown if it isn't.
