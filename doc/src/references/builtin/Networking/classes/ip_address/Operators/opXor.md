# opXor
Combine two IP addresses with a bitwise exclusive OR, using the `^` operator.

`spec::ip_address ip_address::opXor(const spec::ip_address&in addr) const;`

## Arguments:
* const spec::ip_address&in addr: the IP address to combine with this one.

## Returns:
spec::ip_address: a new address in which the bits that differ between both addresses are set.

## Remarks:
As equal bits give 0, the result shows where two addresses differ.

Both addresses must be of the same family, either IPv4 or IPv6. Otherwise an exception is thrown.

## Example:
```NVGT
void main() {
	spec::ip_address a("192.168.1.1");
	spec::ip_address b("192.168.1.3");
	spec::ip_address difference = a ^ b;
	alert("Difference", difference); // 0.0.0.2
}
```
