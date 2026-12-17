# opIndex
Get a response header value by name.

`string http::opIndex(const string&in key);`

## Arguments:
* const string&in key: the name of the HTTP response header.

## Returns:
string: the value of the header, or an empty string if not found.

## Remarks:
This operator provides a convenient way to access HTTP response headers using bracket notation. Header names are case-insensitive per HTTP specification. This can only be used after a request has completed.

## Example:
```nvgt
void main() {
	http h;
	h.get("https://httpbin.org/get");
	h.wait();
	string content_type = h["Content-Type"];
	alert("Content-Type", content_type);
	// Also check other headers:
	string server = h["Server"];
	alert("Server", server);
}
```
