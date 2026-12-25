# error_code
The reason why the request got no response, as a last_error_code value.

`const last_error_code http::error_code;`

## Remarks:
This is `LAST_ERROR_NONE` while the request is running, after a response was received, and after a call to reset. A response such as 404 isn't an error here, see the status_code property for that.

The first time that the script notices the end of a failed request, through the complete property or the wait method, `get_last_error()` returns the same code.
