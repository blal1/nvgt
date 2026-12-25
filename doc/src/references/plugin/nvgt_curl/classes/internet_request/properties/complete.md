# complete
Whether the request has finished, successfully or not.

`const bool internet_request::complete;`

## Remarks:
This is false before the first request and while one is running. Check `status_code` to find out whether the request succeeded. If libcurl could not be initialized this never becomes true, but `no_curl` does.

If the request has failed, `get_last_error()` and `get_last_error_text()` tell you why as soon as this property has been read after its end. An answer of the server with a status such as 404 isn't a failure.

## Example:
```NVGT
#pragma plugin nvgt_curl
void main() {
	internet_request req("https://example.com");
	while (!req.complete && !req.no_curl) wait(5);
	if (req.no_curl) alert("Error", "The request could not be started.");
	else if (req.status_code == 0) alert("Error", "The server could not be reached.");
	else alert("Status", req.status_code);
}
```
