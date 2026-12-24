# opCmp
Compare two socket objects, with the `==`, `!=`, `<`, `>`, `<=` and `>=` operators.

`int socket::opCmp(const socket&in other);`

## Arguments:
* const socket&in other: the socket to compare with.

## Returns:
int: 0 if both objects refer to the same underlying socket, otherwise a negative or a positive number.

## Remarks:
Only `==` and `!=` are really useful, to find out whether two objects are copies of each other. The order of different sockets depends on where they are in memory, so it means nothing and changes from run to run.

stream_socket and web_socket have the same operator for objects of their own class: `int stream_socket::opCmp(const stream_socket&in other)` and `int web_socket::opCmp(const web_socket&in other)`.

## Example:
```NVGT
void main() {
	stream_socket first, second;
	alert("Same socket", first == second ? "yes" : "no"); // no
	second = first;
	alert("Same socket", first == second ? "yes" : "no"); // yes
}
```
