# receive_status
Receive the next reply that begins with a status code of 3 digits, as the servers of SMTP, FTP and similar protocols send them.

`int dialog_socket::receive_status(string&out message, const timespan&in timeout = 0);`

## Arguments:
* string&out message: receives the whole reply, including the code. Line feeds separate its lines if there are several.
* const timespan&in timeout = 0: the longest time to wait for a complete reply, in microseconds, such as `5 * SECONDS`.

## Returns:
int: the status code, 0 if the next line doesn't begin with one, or -1 if no complete reply has arrived in time or if the other side has closed the connection, see the eof property.

## Remarks:
If a hyphen follows the code, as in "250-Hello", the reply continues until a line that begins with the same code followed by a space. If only a part of the reply has arrived in time, nothing is lost and you can call this again.

If the connection is closed in the middle of a reply, -1 is returned, message contains the part that has arrived, and get_last_error() returns LAST_ERROR_CONNECTION_LOST.

An exception is thrown if the connection is broken, or if the reply is longer than max_message_size.

## Example:
```nvgt
void main() {
	server_socket server(socket_address("127.0.0.1", 0));
	dialog_socket client(server.address);
	stream_socket@ peer = server.accept(5 * SECONDS);
	peer.send_bytes("250-Hello\r\n250-SIZE 1000000\r\n250 HELP\r\n");
	string message;
	int status = client.receive_status(message, 5 * SECONDS);
	alert("Status " + status, message);
}
```
