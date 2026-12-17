# opImplConv
Implicitly convert a socket address to a string.

`string socket_address::opImplConv() const;`

## Returns:
string: the socket address in "host:port" format.

## Remarks:
This operator allows a socket_address to be used directly where a string is expected. IPv4 addresses are formatted as "x.x.x.x:port", while IPv6 addresses are formatted as "[xxxx::xxxx]:port".

## Example:
```nvgt
void main() {
	socket_address addr("192.168.1.1", 8080);
	string s = addr;
	alert("Address", s); // "192.168.1.1:8080"
	// Works in concatenation:
	string msg = "Connecting to " + addr;
	alert("Status", msg);
}
```
