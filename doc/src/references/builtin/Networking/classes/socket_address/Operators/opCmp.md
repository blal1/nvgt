# opCmp
Compare two socket addresses for ordering.

`int socket_address::opCmp(const socket_address&in other);`

## Arguments:
* const socket_address&in other: the socket address to compare with.

## Returns:
int: -1 if this address is less than other, 1 if greater, 0 if equal.

## Remarks:
This operator enables comparison operators (<, >, <=, >=) between socket addresses. Addresses are first compared by IP address, then by port number if the IP addresses are equal.

## Example:
```nvgt
void main() {
	socket_address a("192.168.1.1", 80);
	socket_address b("192.168.1.1", 443);
	if (a < b) alert("Compare", "Port 80 sorts before port 443");
}
```
