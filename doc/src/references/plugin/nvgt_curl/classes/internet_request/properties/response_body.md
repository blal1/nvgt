# response_body
The response body content from the server.

`const string internet_request::response_body;`

## Remarks:
This property contains the body of the HTTP response (the actual content returned by the server). For text responses like HTML or JSON, you can use this directly. For binary data, the string will contain the raw bytes.

If a `path` was set (for downloading to a file), this property will be empty and the response will be in the specified file instead.

Only access this property after `complete` is true; while `in_progress` is true, the data may be actively changing.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request@ req = internet_request("https://httpbin.org/json");
	while (!req.complete) wait(5);
	
	if (req.status_code == 200) {
		alert("Response", req.response_body);
	}
}
```
