# internet_request
The `internet_request` class provides a simple interface for making HTTP, HTTPS, FTP, and SMTP requests using libcurl. Requests run asynchronously in a background thread, allowing your script to continue while the request completes.

## Constructors

`internet_request@ internet_request();`

`internet_request@ internet_request(const string& url, bool autoperform = true);`

`internet_request@ internet_request(const string& url, const string& path, bool autoperform = true);`

`internet_request@ internet_request(const string& url, const string& username, const string& password, bool autoperform = true);`

## Arguments:
* const string& url: the URL to request.
* const string& path: a file path to save the response body to instead of storing it in memory.
* const string& username: username for HTTP Basic authentication.
* const string& password: password for HTTP Basic authentication.
* bool autoperform = true: if true, the request starts immediately; if false, you must call `perform()` manually.

## Remarks:
When `autoperform` is true (the default), the request begins executing immediately upon construction. Check the `complete` property to know when the request has finished, and `in_progress` to know if it's currently running.

If the request fails to initialize (e.g., curl is unavailable), the `no_curl` property will be true.

For requests that download large files, use the constructor with the `path` parameter to save directly to disk instead of holding the entire response in memory.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	// Simple GET request (auto-starts)
	internet_request@ req1 = internet_request("https://httpbin.org/get");
	
	// Request that saves to file
	internet_request@ req2 = internet_request("https://example.com/largefile.zip", "output.zip");
	
	// Request with authentication
	internet_request@ req3 = internet_request("https://api.example.com/data", "myuser", "mypassword");
	
	// Manual control - don't auto-start
	internet_request@ req4 = internet_request("https://httpbin.org/get", false);
	// ... configure headers or other settings ...
	req4.perform(); // Start manually
	
	// Wait for first request
	while (!req1.complete) wait(5);
	alert("Result", "Status: " + req1.status_code);
}
```
