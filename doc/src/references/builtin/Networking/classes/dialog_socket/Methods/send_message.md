# send_message
Send a line of text.

`void dialog_socket::send_message(const string&in message);`

## Arguments:
* const string&in message: the line, without a line break at its end.

## Remarks:
A carriage return and a line feed are added, which is how nearly all text protocols end a line.

An exception is thrown if the message contains a line break, as text that a player has typed could otherwise add commands of its own. To send several lines, call this for each of them, or use send_bytes(). An exception is also thrown if the connection is broken.
