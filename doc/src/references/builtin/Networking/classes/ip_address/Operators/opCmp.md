# opCmp
Compare two IP addresses for ordering.

`int ip_address::opCmp(const ip_address&in other);`

## Arguments:
* const ip_address&in other: the IP address to compare with.

## Returns:
int: -1 if this address is less than other, 1 if greater, 0 if equal.

## Remarks:
This operator enables comparison operators (<, >, <=, >=) between IP addresses. Addresses are compared byte by byte. IPv4 addresses are considered less than IPv6 addresses.

## Example:
```nvgt
void main() {
	ip_address a("10.0.0.1");
	ip_address b("192.168.1.1");
	if (a < b) alert("Compare", "10.0.0.1 is less than 192.168.1.1");
}
```
