# response_timeout
How many milliseconds the script has to answer a request, 30000 by default.

`int http_server::response_timeout;`

## Remarks:
After that the client receives the status 503, and respond() returns false. A change affects requests that arrive later.
