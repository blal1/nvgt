# set_header
Sets a custom HTTP header for the request.

`void internet_request::set_header(const string& key, const string& value);`

## Arguments:
* const string& key: the header name (e.g., "Content-Type", "Authorization").
* const string& value: the header value.

## Remarks:
This method adds or replaces an HTTP header that will be sent with the request. Common headers include:
* `Content-Type`: specifies the format of POST data (e.g., `application/json`, `application/x-www-form-urlencoded`)
* `Authorization`: custom authorization tokens (e.g., `Bearer <token>`)
* `Accept`: specifies acceptable response formats

Set the headers before starting the request. Unlike the other methods, this one doesn't check whether a request is in progress, and changing the headers while one is starting isn't safe. Headers aren't used for FTP and mail.

Headers stay set for later requests until `reset()` is called.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	req.set_url("https://api.example.com/data");
	
	// Set multiple headers
	req.set_header("Content-Type", "application/json");
	req.set_header("Authorization", "Bearer my-api-token");
	req.set_header("Accept", "application/json");
	req.set_header("X-Custom-Header", "custom-value");
	
	req.set_payload("{\"query\": \"test\"}");
	req.perform();
	
	while (!req.complete) wait(5);
	alert("Response", "Status: " + req.status_code);
}
```
