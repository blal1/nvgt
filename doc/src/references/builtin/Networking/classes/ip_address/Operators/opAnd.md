# opAnd
Combine two IP addresses with a bitwise AND, using the `&` operator.

`spec::ip_address ip_address::opAnd(const spec::ip_address&in addr) const;`

## Arguments:
* const spec::ip_address&in addr: the IP address to combine with this one.

## Returns:
spec::ip_address: a new address in which only the bits set in both addresses are set.

## Remarks:
This is used with network masks. An address combined with the mask of its network gives the address of the network itself, so two addresses are on the same network if they give the same result.

Both addresses must be of the same family, either IPv4 or IPv6. Otherwise an exception is thrown.

## Example:
```NVGT
void main() {
	spec::ip_address host("192.168.1.100");
	spec::ip_address other("192.168.1.7");
	spec::ip_address mask("255.255.255.0");
	spec::ip_address network_address = host & mask;
	alert("Network address", network_address); // 192.168.1.0
	alert("On the same network", (other & mask) == network_address ? "yes" : "no"); // yes
}
```
