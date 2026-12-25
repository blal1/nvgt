# eof
Whether the other side has closed the connection and everything that it sent has been received.

`const bool dialog_socket::eof;`

## Remarks:
This changes when receive_message() or receive_status() finds out that the connection was closed, so check it after one of them returned nothing.
