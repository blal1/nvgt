# timeout
How many milliseconds to wait for the server to respond before giving up.

`int smtp_client::timeout;`

## Remarks:
This defaults to 30000, 30 seconds. It limits each wait for an answer, from the server's greeting to logging in and sending messages, but not how long the connection itself may take to be made. Set it before calling connect().
