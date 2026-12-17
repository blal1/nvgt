# opAnd
Perform a bitwise AND operation between two IP addresses.

`ip_address ip_address::opAnd(const ip_address&in addr) const;`

## Arguments:
* const ip_address&in addr: the IP address to AND with.

## Returns:
ip_address: a new IP address containing the bitwise AND result.

## Remarks:
This operator is primarily useful for subnet masking operations. By ANDing an IP address with a subnet mask, you can determine the network address. Both addresses should be of the same family (IPv4 or IPv6) for meaningful results.

## Example:
```nvgt
void main() {
	ip_address host("192.168.1.100");
	ip_address mask("255.255.255.0");
	ip_address network = host & mask;
	alert("Network address", network); // 192.168.1.0
}
```
