# reset
Resets the request object to its initial state.

`void internet_request::reset();`

## Remarks:
This method clears all settings and response data, returning the `internet_request` object to its initial state as if it were newly created. This includes the URL, path, authentication, headers, payload, mail addresses, user agent, debug file, redirect settings, `ssl_verify_certificates`, which becomes true again, and all response data.

This method has no effect if a request is currently in progress.

Use `reset()` when you want to reuse an `internet_request` object for a completely different request without creating a new object.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	
	// First request
	req.perform("https://httpbin.org/get");
	while (!req.complete) wait(5);
	alert("First", "Status: " + req.status_code);
	
	// Reset and make a completely different request
	req.reset();
	req.set_header("Content-Type", "application/json");
	req.post("https://httpbin.org/post", "{\"test\": true}");
	while (!req.complete) wait(5);
	alert("Second", "Status: " + req.status_code);
}
```
