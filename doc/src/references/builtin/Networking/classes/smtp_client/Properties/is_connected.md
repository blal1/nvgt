# is_connected
Whether the client is connected to the server.

`const bool smtp_client::is_connected;`

## Remarks:
This becomes true when connect() succeeds and false when close() is called. It doesn't notice that the server has closed the connection in the meantime, which some do after a few minutes without activity. In that case the next operation fails.
