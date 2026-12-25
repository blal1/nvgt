# url_post
Make an HTTP POST request and wait for the response.

`string url_post(const string&in url, const string&in data, http_response&out response = void);`

## Arguments:
* const string&in url: the URL to post to, with a scheme of http or https.
* const string&in data: the body of the request. Unless the request says otherwise, servers take it to be form data, such as `name=Sam&score=1500`.
* http_response&out response = void: if given, receives the status and headers of the response, or a status of 0 if no response arrived.

## Returns:
string: the body of the response, or an empty string if the request failed.

## Remarks:
This blocks the script until the request finishes. To keep the game running during a request, use the http class, which this function uses. The request is sent with a Content-Type of application/x-www-form-urlencoded, url_encode() can encode the values in it.

In BGT, the returned string contained an error message if the request failed. Here it is empty, and the status of the response tells what happened.

If no response arrives, `get_last_error()` and `get_last_error_text()` tell you why. A response with an error status such as 404 doesn't count as a failure here.

## Example:
```NVGT
void main() {
	string name = input_box("Name", "Enter your name");
	http_response response;
	string answer = url_post("https://example.com/scores", "name=" + url_encode(name, "&=+#") + "&score=1500", response);
	if (response.status == 200) alert("The server answered", answer);
	else alert("Error", "The score could not be sent, status " + response.status);
}
```
