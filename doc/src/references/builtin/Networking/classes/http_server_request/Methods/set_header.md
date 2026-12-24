# set_header
Set a header of the answer, before calling respond() or accept_web_socket().

`void http_server_request::set_header(const string&in name, const string&in value);`

## Arguments:
* const string&in name: the name of the header, such as `Location`.
* const string&in value: its value. An exception is thrown if the name or the value contains a line break.

## Remarks:
The type and the length of the body are set by respond().
