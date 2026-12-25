# error_text
Describes why the request got no response.

`const string http::error_text;`

## Remarks:
This is empty whenever the error_code property is `LAST_ERROR_NONE`.

## Example:
```NVGT
void main() {
	http h;
	h.max_retries = 1;
	h.get("http://127.0.0.1:1/"); // Normally no server listens there.
	h.wait();
	if (h.error_code != LAST_ERROR_NONE) alert("The request failed", h.error_text);
	else alert("Response", h.status_code);
}
```
