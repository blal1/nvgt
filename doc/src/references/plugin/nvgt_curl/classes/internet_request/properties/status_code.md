# status_code
The status code that the server returned, such as 200 for success or 404 if nothing was found.

`const int internet_request::status_code;`

## Remarks:
This is only set once the request is complete. It is 0 if no answer arrived, for example because the server could not be reached or its certificate was rejected.

FTP and mail servers use codes of their own, for example 226 for a completed transfer and 250 for an accepted message.
