# response_headers
The HTTP response headers from the server.

`const string internet_request::response_headers;`

## Remarks:
This property contains all HTTP headers returned by the server as a single string. Each header is on its own line. Common headers include Content-Type, Content-Length, Date, Server, etc.

This property is populated even when downloading to a file (when `path` is set).

Only access this property after `complete` is true.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request@ req = internet_request("https://httpbin.org/get");
	while (!req.complete) wait(5);
	
	alert("Headers", req.response_headers);
}
```
