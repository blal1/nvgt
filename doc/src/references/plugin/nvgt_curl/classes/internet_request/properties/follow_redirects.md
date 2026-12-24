# follow_redirects
Whether the request goes on to the new address when the server answers that something has moved. The default is true.

`bool internet_request::follow_redirects;`

## Remarks:
Set this before starting the request. If it is false, `status_code` is the code of the redirect, such as 301 or 302, and the new address is in the Location header of `response_headers`.
