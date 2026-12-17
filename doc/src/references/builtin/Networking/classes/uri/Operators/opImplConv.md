# opImplConv
Implicitly convert a URI to a string.

`string uri::opImplConv() const;`

## Returns:
string: the full URI as a string.

## Remarks:
This operator allows a uri object to be used directly where a string is expected. The resulting string contains all URI components in their proper format, such as "https://user@example.com:8080/path?query=value#fragment".

## Example:
```nvgt
void main() {
	uri u("https://nvgt.dev/docs");
	string s = u; // Implicit conversion
	alert("URI string", s);
	// Also works in concatenation:
	string message = "Visiting: " + u;
	alert("Status", message);
}
```
