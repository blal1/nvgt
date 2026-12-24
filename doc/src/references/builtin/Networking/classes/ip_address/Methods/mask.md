# mask
Mask the address, keeping only the bits that are set in a mask.

1. `void ip_address::mask(const spec::ip_address&in mask);`
2. `void ip_address::mask(const spec::ip_address&in mask, const spec::ip_address&in set);`

## Arguments:
* const spec::ip_address&in mask: the mask to apply, such as 255.255.255.0.
* const spec::ip_address&in set (2): an address whose bits replace the bits removed by the mask.

## Remarks:
This only works with IPv4 addresses.

## Example:
```NVGT
void main() {
	// Find out whether two addresses belong to the same local network.
	spec::ip_address a("192.168.1.20"), b("192.168.1.77"), netmask("255.255.255.0");
	a.mask(netmask);
	b.mask(netmask);
	alert("Network", string(a) + ", same network: " + (a == b)); // 192.168.1.0, same network: true
}
```
