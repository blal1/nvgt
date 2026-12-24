# max_redirects
The maximum number of redirects to follow before giving up. The default is 50.

`int internet_request::max_redirects;`

## Remarks:
This only matters if `follow_redirects` is true. Set it before starting the request.
