# url_request
Make an HTTP request with any method and wait for the response.

`string url_request(const string&in method, const string&in url, const string&in data = "", http_response&out response = void);`

## Arguments:
* const string&in method: the method of the request, such as HTTP_PUT or HTTP_DELETE.
* const string&in url: the URL to request, with a scheme of http or https.
* const string&in data = "": the body of the request, if any.
* http_response&out response = void: if given, receives the status and headers of the response, or a status of 0 if no response arrived.

## Returns:
string: the body of the response, or an empty string if the request failed.

## Remarks:
This blocks the script until the request finishes. To keep the game running during a request, use the http class, which this function uses.

If no response arrives, `get_last_error()` and `get_last_error_text()` tell you why. A response with an error status such as 404 doesn't count as a failure here.

## Example:
```NVGT
void main() {
	http_response response;
	url_request(HTTP_HEAD, "https://nvgt.dev", "", response); // Ask only for the headers.
	alert("Status", response.status);
}
```
