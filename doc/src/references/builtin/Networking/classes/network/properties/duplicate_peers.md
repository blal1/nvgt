# duplicate_peers
How many peers may be connected from the same IP address at once.

`uint network::duplicate_peers;`

## Remarks:
There is effectively no limit by default. A limit on a server prevents one computer from taking all of its places. Don't set it too low, because players in one household or school often share an address.

Set this after calling a setup method. Before that it has no effect, and reading it gives 4294967295. Each new setup starts with the default again.

## Example:
```NVGT
void main() {
	network server;
	if (!server.setup_server(12345, 2, 100)) return;
	server.duplicate_peers = 5;
	alert("Server", "At most " + server.duplicate_peers + " connections are accepted from one address.");
	server.destroy();
}
```
