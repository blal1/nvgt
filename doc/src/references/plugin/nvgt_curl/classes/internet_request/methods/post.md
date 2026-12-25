# post
Sends an HTTP POST request with a payload.

`bool internet_request::post(const string& url, const string& payload, const string& path = "");`

## Arguments:
* const string& url: the URL to POST to.
* const string& payload: the data to send in the request body.
* const string& path = "": optional file path to save the response to instead of storing in memory.

## Returns:
True if the request was successfully started, false otherwise.

## Remarks:
An empty payload isn't sent as a POST, the request then becomes a GET. If the request is redirected, libcurl usually follows with a GET.

This is a convenience method that sets the URL, payload, and optionally the output path, then starts the request. For JSON APIs, remember to set the `Content-Type` header to `application/json` before calling this method.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```nvgt
#pragma plugin nvgt_curl
void main() {
	internet_request req;
	
	// Set JSON content type
	req.set_header("Content-Type", "application/json");
	
	// POST JSON data
	string json_data = "{\"username\": \"test\", \"score\": 1000}";
	req.post("https://httpbin.org/post", json_data);
	
	while (!req.complete) wait(5);
	
	if (req.status_code == 200) {
		alert("Success", "Data posted successfully!\n\n" + req.response_body.substr(0, 500));
	} else {
		alert("Error", "POST failed with status: " + req.status_code);
	}
}
```
