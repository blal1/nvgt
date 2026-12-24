# keepalive_timeout
How many milliseconds after a request was sent its connection can still be used for the next one when keepalive is enabled.

`uint http::keepalive_timeout;`

## Remarks:
This defaults to 10000, 10 seconds. After that, the next request opens a new connection, see keepalive. Servers close idle connections after a time of their own, often 5 seconds or more.
