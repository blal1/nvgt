# opCom
Perform a bitwise complement (NOT) operation on an IP address.

`ip_address ip_address::opCom() const;`

## Returns:
ip_address: a new IP address with all bits inverted.

## Remarks:
The bitwise complement operator inverts all bits in the IP address. This is useful for calculating wildcard masks from subnet masks or other network calculations. For IPv4, `~255.255.255.0` yields `0.0.0.255`.

## Example:
```nvgt
void main() {
	ip_address subnet_mask("255.255.255.0");
	ip_address wildcard = ~subnet_mask;
	alert("Wildcard mask", wildcard); // 0.0.0.255
}
```
