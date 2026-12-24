# keepalive
Whether the connection is kept open after a request, so that the next one can use it.

`bool http::keepalive;`

## Remarks:
This defaults to false.

If it is true, the next request made with the same http object goes over the same connection, which saves the time needed to connect. This is worthwhile when sending many requests to one server, especially with https. A new connection is opened instead if the scheme, the host or the port is different, if the response wasn't received to its end, if the server has closed the connection, or if keepalive_timeout has passed.

A server can close the connection at the very moment that a request is sent. A request without a body that is safe to repeat, such as GET, is then sent again on a new connection without using up one of the max_retries. For others, such as POST, this counts as a network error, so set this to false if a POST request with a max_retries of 1 must not fail for that reason.

The connection is closed when the http object is destroyed or reset() is called.
