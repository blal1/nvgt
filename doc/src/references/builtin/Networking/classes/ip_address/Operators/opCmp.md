# opCmp
Compare two IP addresses for order, with the `<`, `>`, `<=` and `>=` operators.

`int ip_address::opCmp(const spec::ip_address&in other);`

## Arguments:
* const spec::ip_address&in other: the IP address to compare with.

## Returns:
int: a negative number if this address comes before the other, a positive number if it comes after it, or 0 if they are equal.

## Remarks:
Addresses are compared by their numbers, not as text, so 9.0.0.1 comes before 10.0.0.1. Every IPv4 address comes before every IPv6 address.

## Example:
```NVGT
void main() {
	spec::ip_address a("9.0.0.1");
	spec::ip_address b("10.0.0.1");
	if (a < b) alert("Compare", "" + a + " comes before " + b);
	// The same comparison makes it possible to check whether an address is in a range.
	spec::ip_address first("10.0.0.0"), last("10.0.0.255");
	alert("In range", b >= first && b <= last ? "yes" : "no"); // yes
}
```
