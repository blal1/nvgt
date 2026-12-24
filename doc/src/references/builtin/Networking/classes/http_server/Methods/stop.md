# stop
Stop the server and end its connections.

`void http_server::stop();`

## Remarks:
Requests that weren't answered receive the status 503, and answers that are being sent get up to a second to finish. This usually takes about a quarter of a second. Web sockets that the script has accepted remain open, and http_server_request objects can still be read. The server can be started again.
