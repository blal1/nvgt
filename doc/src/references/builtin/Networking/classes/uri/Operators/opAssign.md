# opAssign
Copy another URI into this one, or parse a string into it, with the `=` operator.

1. `spec::uri& uri::opAssign(const spec::uri&in other);`
2. `spec::uri& uri::opAssign(const string&in uri);`

## Arguments:
* const spec::uri&in other (1): the URI to copy.
* const string&in uri (2): the text to parse.

## Returns:
spec::uri&: a reference to this URI.

## Remarks:
If the text isn't a valid URI an exception is thrown, so use try and catch for text that comes from a user.

## Example:
```NVGT
void main() {
	spec::uri u;
	u = "https://nvgt.dev/docs";
	alert("Host", u.host); // nvgt.dev
	spec::uri other("https://example.com");
	u = other;
	alert("Host", u.host); // example.com
	try {
		u = "http://[::1/no closing bracket";
	} catch {
		alert("Invalid address", get_exception_info());
	}
}
```
