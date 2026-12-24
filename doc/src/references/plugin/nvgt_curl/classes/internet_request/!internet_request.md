# internet_request
Makes an HTTP, HTTPS, FTP, FTPS or SMTP request with libcurl. The request runs in a background thread, so the script can continue in the meantime.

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

If the request could not be started, the `no_curl` property becomes true. In that case `complete` never does.

Keep a handle to the object until `complete` is true. There is no way to cancel a request, and letting go of the last handle while one is running can crash the program, because the background thread goes on using the object. There are no timeout settings either, so a server that accepts the connection but never answers can keep a request running for a long time. The built-in http class has neither problem.

The certificates of web servers aren't checked, see the main page of this plugin.

An `ftp://` or `ftps://` URL downloads the file that it points to, or uploads the payload to that place if one has been set. If such a URL ends with a slash, it gives a list of the files in that directory.

Settings such as the payload, the headers and the path are kept from one request to the next. Call `reset()` before using the object for something else.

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
	
	// All of them must finish before the objects may be released.
	while (!req1.complete || !req2.complete || !req3.complete || !req4.complete) wait(5);
	alert("Result", "Status: " + req1.status_code);
}
```
