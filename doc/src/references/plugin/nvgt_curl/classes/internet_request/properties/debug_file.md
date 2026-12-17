# debug_file
Path to a file for logging detailed request/response information.

`string internet_request.debug_file;`

## Remarks:
When set to a file path before performing a request, detailed debug information about the request and response will be written to that file. This includes HTTP headers, SSL/TLS negotiation details, and other diagnostic information.

This is useful for troubleshooting connection issues or inspecting the exact data being sent and received.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	req.debug_file = "curl_debug.log";
	req.perform("https://httpbin.org/get");
	
	while (!req.complete) wait(5);
	
	alert("Done", "Debug info written to curl_debug.log");
}
```
