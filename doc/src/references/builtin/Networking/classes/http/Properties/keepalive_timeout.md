# keepalive_timeout
How many milliseconds an idle connection is kept open when keepalive is enabled.

`uint http::keepalive_timeout;`

## Remarks:
This defaults to 10000, 10 seconds. As the connection is closed when the request ends, this rarely matters, see keepalive.
