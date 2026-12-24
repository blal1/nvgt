# path
The decoded path without the query, such as `/my page`.

`const string http_server_request::path;`

## Remarks:
It can contain anything, including `..`, so never use it as a file name without checking it.
