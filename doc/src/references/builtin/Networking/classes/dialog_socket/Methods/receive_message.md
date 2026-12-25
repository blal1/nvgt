# receive_message
Receive the next line of text.

`bool dialog_socket::receive_message(string&out message, const timespan&in timeout = 0);`

## Arguments:
* string&out message: receives the line without its line break. It can be empty.
* const timespan&in timeout = 0: the longest time to wait for a complete line, in microseconds, such as `5 * SECONDS`.

## Returns:
bool: true if a line was received, false if no complete line has arrived in time or if the other side has closed the connection, see the eof property.

## Remarks:
Without a timeout this returns at once, so in the game loop call it until it returns false.

A line ends with a line feed, or with a carriage return and a line feed. If the connection is closed after text without a line break, this text is returned as the last line.

An exception is thrown if the connection is broken, or if a line is longer than max_message_size.

## Example:
```nvgt
void main() {
	server_socket server(socket_address("127.0.0.1", 0));
	dialog_socket client(server.address);
	stream_socket@ peer = server.accept(5 * SECONDS);
	peer.send_bytes("You are in a forest.\r\nA wolf ho");
	peer.send_bytes("wls.\r\n");
	peer.close();
	string message, text;
	while (!client.eof) {
		while (client.receive_message(message)) text += message + "\n";
		wait(5);
	}
	alert("Received", text);
}
```
