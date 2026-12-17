# http_status_reason
Get the standard reason phrase of an HTTP status, such as `Not Found` for HTTP_NOT_FOUND.

`const string& http_status_reason(http_status status);`

## Arguments:
* http_status status: the status, a value of the http_status enum.

## Returns:
const string&: the reason phrase (a constant reference to avoid copying).

## Example
```nvgt
void main() {
	string reason = http_status_reason(HTTP_NOT_FOUND);
	alert("Status", "404 means: " + reason);  // "Not Found"

	// Useful for logging HTTP responses
	http h;
	h.get("https://example.com/nonexistent");
	alert("Response", "" + h.status_code + " " + http_status_reason(http_status(h.status_code)));
}
```
