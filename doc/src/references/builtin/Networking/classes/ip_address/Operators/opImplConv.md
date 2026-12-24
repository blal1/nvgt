# opImplConv
Convert an IP address to text. This happens by itself wherever a string is expected.

`string ip_address::opImplConv() const;`

## Returns:
string: the address as text, such as `192.168.1.1` or `fe80::1`.

## Remarks:
An address can be assigned to a string variable, passed to a function that takes a string, or added to the end of a string. An expression that begins with an address, such as `addr + " is online"`, doesn't compile, because the address has no + operator. Write `string(addr) + " is online"` or `"" + addr + " is online"` instead.

## Example:
```NVGT
void main() {
	spec::ip_address addr("10.0.0.1");
	string text = addr;
	string message = "Connected to " + addr;
	string status = string(addr) + " is online";
	alert(text, message + "\n" + status);
}
```
