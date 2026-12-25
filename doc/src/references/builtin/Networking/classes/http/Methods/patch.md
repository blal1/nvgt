# patch
Start an HTTP PATCH request in the background. This sends a body describing changes to make to what is at the URL.

`bool http::patch(const spec::uri&in url, const string&in body, const name_value_collection@ headers = null, const http_credentials@ creds = null);`

## Arguments:
* const spec::uri&in url: the URL to request, which must have a scheme of http or https. A string can be passed directly.
* const string&in body: the body of the request, such as form data or JSON.
* const name_value_collection@ headers = null: extra headers to send with the request, such as `{{"Accept", "application/json"}}`.
* const http_credentials@ creds = null: credentials to authenticate with if the server asks for them.

## Returns:
bool: true if the request was started, false if the URL's scheme isn't http or https or a request is already running.

## Remarks:
Any previous request made with this object is reset first. While the request runs, its status_code, response_headers, progress and response_body can be checked, and complete becomes true when it has finished, whether or not it succeeded.

## Example:
```nvgt
void main() {
	http h;
	if (!h.patch("https://example.com/saves/kim", """{"level": 6}""", {{"Content-Type", "application/json"}})) return;
	h.wait(); // In a game, check the complete property in the main loop instead.
	if (h.status_code >= 200 && h.status_code < 300) alert("Save", "Only the level was changed.");
	else alert("Error", "The server answered with status " + h.status_code + ".");
}
```
