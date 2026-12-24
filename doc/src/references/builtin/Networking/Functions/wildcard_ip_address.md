# wildcard_ip_address
Get the wildcard address of an address family, which a server binds to in order to listen on every network interface.

`spec::ip_address spec::wildcard_ip_address(spec::ip_address_family family);`

## Arguments:
* spec::ip_address_family family: the family of the address, a value of the spec::ip_address_family enum.

## Returns:
spec::ip_address: 0.0.0.0 for IPv4 or :: for IPv6.

## Example:
```NVGT
void main() {
	spec::ip_address v4 = spec::wildcard_ip_address(spec::IP_FAMILY_IPV4);
	spec::ip_address v6 = spec::wildcard_ip_address(spec::IP_FAMILY_IPV6);
	alert("Wildcard addresses", string(v4) + " and " + v6); // 0.0.0.0 and ::
}
```
