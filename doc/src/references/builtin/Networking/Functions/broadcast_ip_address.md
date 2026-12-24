# broadcast_ip_address
Get the IPv4 broadcast address.

`spec::ip_address spec::broadcast_ip_address();`

## Returns:
spec::ip_address: 255.255.255.255.

## Example:
```NVGT
void main() {
	spec::ip_address addr = spec::broadcast_ip_address();
	alert("Broadcast address", string(addr) + (addr.is_broadcast ? " is" : " isn't") + " a broadcast address.");
}
```
