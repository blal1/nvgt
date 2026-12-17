# opAssign
Assign a URI to this object.

1. `uri& uri::opAssign(const uri&in other);`
2. `uri& uri::opAssign(const string&in uri);`

## Arguments:
* const uri&in other (1): another URI object to copy.
* const string&in uri (2): a URI string to parse and assign.

## Returns:
uri&: a reference to this URI after assignment.

## Example:
```nvgt
void main() {
	uri u;
	u = "https://nvgt.dev/docs";
	alert("Assigned URI", u.host);
	uri other("https://example.com");
	u = other;
	alert("Copied URI", u.host);
}
```
