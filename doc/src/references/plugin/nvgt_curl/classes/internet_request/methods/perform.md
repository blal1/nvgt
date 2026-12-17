# perform
Starts or restarts an HTTP request.

`bool internet_request.perform();`

`bool internet_request.perform(const string& url);`

## Arguments (URL overload):
* const string& url: the URL to request, replacing any previously set URL.

## Return Value:
True if the request was successfully started, false if it couldn't be started (e.g., if another request is already in progress).

## Remarks:
This method starts the request in a background thread. If a request is already in progress (`in_progress` is true), this method returns false and does nothing.

If a previous request has completed, calling `perform()` again will restart the request, clearing the previous response data.

If you created the `internet_request` with `autoperform = false`, you must call this method to start the request.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	// Create without auto-performing
	internet_request req;
	req.set_url("https://httpbin.org/get");
	req.user_agent = "My NVGT App/1.0";
	
	// Now start the request
	if (req.perform()) {
		alert("Started", "Request is now in progress");
	}
	
	while (!req.complete) wait(5);
	alert("Done", "Status: " + req.status_code);
	
	// Make another request to a different URL
	req.perform("https://httpbin.org/ip");
	while (!req.complete) wait(5);
	alert("IP", req.response_body);
}
```
