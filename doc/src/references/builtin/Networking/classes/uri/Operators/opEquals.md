# opEquals
Compare two URIs for equality.

1. `bool uri::opEquals(const uri&in other);`
2. `bool uri::opEquals(const string&in uri);`

## Arguments:
* const uri&in other (1): another URI object to compare.
* const string&in uri (2): a URI string to compare.

## Returns:
bool: true if the URIs are equal, false otherwise.

## Remarks:
Two URIs are considered equal if all their components (scheme, host, port, path, query, fragment) are identical. The comparison is case-sensitive for paths and queries, but case-insensitive for scheme and host.

## Example:
```nvgt
void main() {
	uri a("https://nvgt.dev/docs");
	uri b("https://nvgt.dev/docs");
	uri c("https://nvgt.dev/other");
	alert("Test", a == b ? "Equal" : "Not equal"); // Equal
	alert("Test", a == c ? "Equal" : "Not equal"); // Not equal
	alert("Test", a == "https://nvgt.dev/docs" ? "Equal" : "Not equal"); // Equal
}
```
