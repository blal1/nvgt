# no_curl
Whether the request could not be started because libcurl or its thread failed to initialize.

`const bool internet_request::no_curl;`

## Remarks:
This is normally false. If it is true the object can't be used, and `complete` will not become true. It doesn't say anything about whether the server could be reached.
