# opCom
Invert every bit of an IP address, with the `~` operator.

`spec::ip_address ip_address::opCom() const;`

## Returns:
spec::ip_address: a new address with all bits inverted.

## Remarks:
Inverting a network mask gives the part of an address that identifies a computer within its network. For example, `~` applied to 255.255.255.0 gives 0.0.0.255.

## Example:
```NVGT
void main() {
	spec::ip_address host("192.168.1.100");
	spec::ip_address mask("255.255.255.0");
	spec::ip_address host_mask = ~mask;
	alert("Inverted mask", host_mask); // 0.0.0.255
	alert("Host part", host & host_mask); // 0.0.0.100
}
```
