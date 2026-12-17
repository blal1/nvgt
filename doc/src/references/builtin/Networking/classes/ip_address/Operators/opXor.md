# opXor
Perform a bitwise XOR operation between two IP addresses.

`ip_address ip_address::opXor(const ip_address&in addr) const;`

## Arguments:
* const ip_address&in addr: the IP address to XOR with.

## Returns:
ip_address: a new IP address containing the bitwise XOR result.

## Remarks:
The bitwise XOR operation can be useful for network calculations or toggling specific bits in an address. Both addresses should be of the same family (IPv4 or IPv6) for meaningful results.

## Example:
```nvgt
void main() {
	ip_address a("192.168.1.1");
	ip_address b("255.255.255.255");
	ip_address result = a ^ b;
	alert("XOR result", result); // 63.87.254.254
}
```
