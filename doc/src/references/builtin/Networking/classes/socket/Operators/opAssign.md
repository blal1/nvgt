# opAssign
Make this object refer to the socket of another one, with the `=` operator.

1. `socket& socket::opAssign(const socket&in socket);`
2. `stream_socket& stream_socket::opAssign(const socket&in sock);`
3. `stream_socket& stream_socket::opAssign(const stream_socket&in socket);`
4. `web_socket& web_socket::opAssign(const socket&in sock);`
5. `web_socket& web_socket::opAssign(const web_socket&in socket);`
6. `server_socket& server_socket::opAssign(const socket&in sock);`
7. `server_socket& server_socket::opAssign(const server_socket&in socket);`
8. `datagram_socket& datagram_socket::opAssign(const socket&in sock);`
9. `datagram_socket& datagram_socket::opAssign(const datagram_socket&in socket);`
10. `dialog_socket& dialog_socket::opAssign(const socket&in sock);`
11. `dialog_socket& dialog_socket::opAssign(const dialog_socket&in socket);`

## Arguments:
* const socket&in socket (1), const socket&in sock (2, 4, 6, 8, 10), const stream_socket&in socket (3), const web_socket&in socket (5), const server_socket&in socket (7), const datagram_socket&in socket (9), const dialog_socket&in socket (11): the socket to refer to.

## Returns:
A reference to this object.

## Remarks:
The connection is not copied. Both objects use the same one, which closes when the last of them is destroyed or when close() is called on either. The socket that this object used before is released.

Forms 2, 4, 6, 8 and 10 are for a socket object that you know to be of the class on the left side. An exception is thrown if it isn't.
