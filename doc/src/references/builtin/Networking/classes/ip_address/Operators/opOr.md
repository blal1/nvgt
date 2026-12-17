# opOr
Perform a bitwise OR operation between two IP addresses.

`ip_address ip_address::opOr(const ip_address&in addr) const;`

## Arguments:
* const ip_address&in addr: the IP address to OR with.

## Returns:
ip_address: a new IP address containing the bitwise OR result.

## Remarks:
This operator can be used in conjunction with subnet masks for calculating broadcast addresses or combining address components. Both addresses should be of the same family (IPv4 or IPv6) for meaningful results.

## Example:
```nvgt
void main() {
	ip_address network("192.168.1.0");
	ip_address host_bits("0.0.0.50");
	ip_address full_address = network | host_bits;
	alert("Full address", full_address); // 192.168.1.50
}
```
