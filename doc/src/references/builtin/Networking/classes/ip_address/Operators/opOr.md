# opOr
Combine two IP addresses with a bitwise OR, using the `|` operator.

`spec::ip_address ip_address::opOr(const spec::ip_address&in addr) const;`

## Arguments:
* const spec::ip_address&in addr: the IP address to combine with this one.

## Returns:
spec::ip_address: a new address in which the bits set in either address are set.

## Remarks:
This puts the network part and the host part of an address together. Combining an address with the inverted mask of its network gives the broadcast address of that network.

Both addresses must be of the same family, either IPv4 or IPv6. Otherwise an exception is thrown.

## Example:
```NVGT
void main() {
	spec::ip_address network_address("192.168.1.0");
	spec::ip_address host_part("0.0.0.50");
	spec::ip_address mask("255.255.255.0");
	alert("Full address", network_address | host_part); // 192.168.1.50
	alert("Broadcast address", network_address | ~mask); // 192.168.1.255
}
```
