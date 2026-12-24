# opAssign
Copy another IP address into this one, with the `=` operator.

`spec::ip_address& ip_address::opAssign(const spec::ip_address&in addr);`

## Arguments:
* const spec::ip_address&in addr: the IP address to copy.

## Returns:
spec::ip_address&: a reference to this address.

## Remarks:
Both the address and its family are copied. To assign text, construct an address from it first, as in the example, or use spec::parse_ip_address() if the text may be invalid.

## Example:
```NVGT
void main() {
	spec::ip_address a("192.168.1.1");
	spec::ip_address b;
	b = a;
	alert("Assigned address", b); // 192.168.1.1
	b = spec::ip_address("::1");
	alert("Assigned address", b); // ::1
}
```
