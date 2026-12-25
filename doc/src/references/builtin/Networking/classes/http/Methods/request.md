# request
Get the part of the response body that has arrived since it was last read.

`string http::request();`

## Returns:
string: the newly arrived data, which is removed from the http object.

## Remarks:
This is the same as reading response_body.

If this returns false, `get_last_error()` and `get_last_error_text()` tell you why. If the request begins but gets no response, see the error_code and error_text properties.
