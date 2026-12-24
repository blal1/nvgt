# get_header
Get a header that the client sent.

`string http_server_request::get_header(const string&in name, const string&in default_value = "") const;`

## Arguments:
* const string&in name: the name of the header, whose case doesn't matter.
* const string&in default_value = "": what to return if there is no such header.

## Returns:
string: the value of the header, or default_value.
