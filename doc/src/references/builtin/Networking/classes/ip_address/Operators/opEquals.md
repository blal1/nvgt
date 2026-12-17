# opEquals
Compare two IP addresses for equality.

`bool ip_address::opEquals(const ip_address&in addr) const;`

## Arguments:
* const ip_address&in addr: the IP address to compare with.

## Returns:
bool: true if both addresses are equal, false otherwise.

## Remarks:
Two IP addresses are considered equal if they have the same address bytes and the same address family.

## Example:
```nvgt
void main() {
	ip_address a("127.0.0.1");
	ip_address b("127.0.0.1");
	ip_address c("192.168.1.1");
	alert("Test", a == b ? "a equals b" : "a not equals b"); // a equals b
	alert("Test", a == c ? "a equals c" : "a not equals c"); // a not equals c
}
```
