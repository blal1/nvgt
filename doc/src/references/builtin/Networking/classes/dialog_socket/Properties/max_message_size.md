# max_message_size
The size in bytes of the longest line or reply that is accepted, 65536 by default.

`uint dialog_socket::max_message_size;`

## Remarks:
When more arrives without the end of the line or reply, receive_message() and receive_status() throw an exception instead of using more and more memory. For receive_status() the lines of a reply count together. As what was received stays there, they throw it again each time, so close the connection.

An exception is thrown if you set this to 0.
