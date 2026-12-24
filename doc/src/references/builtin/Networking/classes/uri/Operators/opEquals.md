# opEquals
Check whether two URIs are the same, with the `==` and `!=` operators.

1. `bool uri::opEquals(const spec::uri&in other);`
2. `bool uri::opEquals(const string&in uri);`

## Arguments:
* const spec::uri&in other (1): the URI to compare with.
* const string&in uri (2): the text to parse and compare with.

## Returns:
bool: true if the URIs are equal, false otherwise.

## Remarks:
Two URIs are equal if they have the same scheme, user info, host, port, path, query and fragment. Upper and lower case are the same thing in the scheme and the host, but not in the other parts. A URI that leaves out the port equals one that gives the usual port of its scheme.

In the second form an exception is thrown if the text isn't a valid URI.

## Example:
```NVGT
void main() {
	spec::uri a("https://nvgt.dev/docs");
	spec::uri b("HTTPS://NVGT.dev:443/docs");
	alert("Test", a == b ? "Equal" : "Not equal"); // Equal
	alert("Test", a == "https://nvgt.dev/Docs" ? "Equal" : "Not equal"); // Not equal, as the case of the path matters.
}
```
