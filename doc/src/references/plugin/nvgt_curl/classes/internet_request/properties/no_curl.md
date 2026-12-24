# no_curl
Whether the last request could not be made because libcurl failed to initialize.

`const bool internet_request::no_curl;`

## Remarks:
This is normally false. If it is true, `complete` will not become true for this request. It doesn't say anything about whether the server could be reached.
