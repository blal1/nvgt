# opEquals
Check whether two IP addresses are the same, with the `==` and `!=` operators.

`bool ip_address::opEquals(const spec::ip_address&in addr) const;`

## Arguments:
* const spec::ip_address&in addr: the IP address to compare with.

## Returns:
bool: true if both have the same family and the same address, false otherwise.

## Remarks:
Comparing addresses is safer than comparing their text, because an IPv6 address can be written in several ways.

An IPv4 address and an IPv6 address are never equal, not even 127.0.0.1 and ::1, which both mean this computer. Use the is_loopback property for that.

## Example:
```NVGT
void main() {
	spec::ip_address a("::1");
	spec::ip_address b("0:0:0:0:0:0:0:1");
	spec::ip_address c("127.0.0.1");
	alert("Test", a == b ? "a equals b" : "a doesn't equal b"); // a equals b
	alert("Test", a == c ? "a equals c" : "a doesn't equal c"); // a doesn't equal c
}
```
