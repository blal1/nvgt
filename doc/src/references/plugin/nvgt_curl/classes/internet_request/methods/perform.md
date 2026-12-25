# perform
Starts the request, or starts it again.

`bool internet_request::perform();`

`bool internet_request::perform(const string& url);`

## Arguments (URL overload):
* const string& url: the URL to request, replacing any previously set URL.

## Returns:
True if the request was successfully started, false if it couldn't be started (e.g., if another request is already in progress).

## Remarks:
This method starts the request in a background thread. If a request is already in progress (`in_progress` is true), this method returns false and does nothing.

If a previous request has completed, calling `perform()` again repeats it, after clearing the previous response. The payload, headers and other settings are kept, so after a `post()` the next `perform()` sends a POST as well. Call `reset()` first if you don't want that.

If you created the `internet_request` with `autoperform = false`, you must call this method to start the request.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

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
	
	// No payload has been set, so this is another GET, to a different URL
	req.perform("https://httpbin.org/ip");
	while (!req.complete) wait(5);
	alert("IP", req.response_body);
}
```
