# opAssign
Assign another socket address to this one.

`socket_address& socket_address::opAssign(const socket_address&in addr);`

## Arguments:
* const socket_address&in addr: the socket address to copy.

## Returns:
socket_address&: a reference to this address after assignment.

## Remarks:
This operator copies both the IP address and port number from the source socket address.

## Example:
```nvgt
void main() {
	socket_address a("192.168.1.1", 8080);
	socket_address b;
	b = a;
	alert("Address", "Host: " + b.host + ", Port: " + b.port);
}
```
