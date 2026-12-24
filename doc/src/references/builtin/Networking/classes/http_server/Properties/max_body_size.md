# max_body_size
The size in bytes of the largest request body that is accepted, 10 MiB by default.

`int http_server::max_body_size;`

## Remarks:
Larger requests receive the status 413 and never reach the script. Bodies are kept in memory, so with a large limit a few clients can use up a lot of it. A web socket accepted from a request also uses the limit as its max_payload_size.
