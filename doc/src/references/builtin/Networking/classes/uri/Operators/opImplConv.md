# opImplConv
Convert a URI to text. This happens by itself wherever a string is expected.

`string uri::opImplConv() const;`

## Returns:
string: the complete URI, such as `https://user@example.com:8080/path?query=value#fragment`.

## Remarks:
A URI can be assigned to a string variable, passed to a function that takes a string, or added to the end of a string. An expression that begins with a URI, such as `u + " was opened"`, doesn't compile, because the URI has no + operator. Write `string(u) + " was opened"` instead.

If the URI contains a password in its user info, the text contains it too, so take care when writing it to a log.

## Example:
```NVGT
void main() {
	spec::uri u("https://nvgt.dev/docs");
	string s = u;
	alert("URI", s);
	alert("Status", "Opening " + u);
}
```
