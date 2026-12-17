# opAssign
Assign another IP address to this one.

`ip_address& ip_address::opAssign(const ip_address&in addr);`

## Arguments:
* const ip_address&in addr: the IP address to copy.

## Returns:
ip_address&: a reference to this address after assignment.

## Remarks:
This operator allows assignment with the `=` operator, copying the address value and family from another ip_address.

## Example:
```nvgt
void main() {
	ip_address a("192.168.1.1");
	ip_address b;
	b = a;
	alert("Assigned address", b);
}
```
