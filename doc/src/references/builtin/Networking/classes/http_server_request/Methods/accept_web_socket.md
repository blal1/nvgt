# accept_web_socket
Answer the request by turning its connection into a web socket.

`web_socket@ http_server_request::accept_web_socket();`

## Returns:
web_socket@: the connection, or null if the request isn't a valid web socket request or can no longer be answered.

## Remarks:
Check is_web_socket and the path first, and answer with respond() to refuse. If this returns null because the request isn't valid, it still has to be answered that way.

The web_socket belongs to the script, and remains open when the server stops. In the game loop, check with `poll(0, SOCKET_SELECT_READ)` whether something has arrived before calling receive_frame(), which waits otherwise. Answer pings with a pong, and drop the connection when a close frame arrives or an exception is thrown.

Browsers let every website connect to web sockets. If only your own pages should be able to, compare the `Origin` header with their address before accepting.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
