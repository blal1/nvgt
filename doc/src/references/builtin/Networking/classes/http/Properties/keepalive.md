# keepalive
Whether the server is asked to keep the connection open after answering.

`bool http::keepalive;`

## Remarks:
This defaults to false.

It currently brings little benefit, because an http object closes its connection at the end of each request and opens a new one for the next. The connection is only reused within a request, when the server asks for credentials and the request is sent again with them. To send many requests over one connection, use http_client or https_client.
