# set_url
Sets the URL for the request.

`void internet_request::set_url(const string& url);`

## Arguments:
* const string& url: the URL to request.

## Remarks:
This method sets the target URL for the next request. It has no effect if a request is currently in progress. Use this when you want to configure a request before starting it manually with `perform()`.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	req.set_url("https://httpbin.org/get");
	req.user_agent = "My Custom Agent";
	req.perform();
	
	while (!req.complete) wait(5);
	alert("Done", "Status: " + req.status_code);
}
```
