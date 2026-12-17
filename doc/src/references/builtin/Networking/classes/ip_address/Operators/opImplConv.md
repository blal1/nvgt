# opImplConv
Implicitly convert an IP address to a string.

`string ip_address::opImplConv() const;`

## Returns:
string: the IP address in its standard string representation.

## Remarks:
This operator allows an ip_address to be used directly where a string is expected, such as in string concatenation or function parameters. IPv4 addresses are formatted as dotted decimal (e.g., "192.168.1.1"), while IPv6 addresses use colon-separated hexadecimal notation.

## Example:
```nvgt
void main() {
	ip_address addr("10.0.0.1");
	string message = "Connected to: " + addr;
	alert("Status", message);
	// Can also pass directly to functions expecting strings:
	// some_function(addr);
}
```
