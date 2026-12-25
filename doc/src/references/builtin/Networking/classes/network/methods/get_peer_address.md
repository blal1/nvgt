# get_peer_address
Get the IP address of a peer.

`string network::get_peer_address(uint64 peer_id) const;`

## Arguments:
* uint64 peer_id: the ID of the peer to check.

## Returns:
string: the IP address, such as `203.0.113.5` or `2001:db8::5`, or an empty string if there is no such peer.

## Remarks:
The port of the peer is not included, so you can compare the result directly, for example to count the connections from one address or to ban it.

Ask for the address when the peer connects and store it if it is needed later, because by the time an event_disconnect arrives the peer is no longer known.

Several players can share one address, for example when they live in the same house, and the address of a player can change from one day to the next. Keep that in mind before banning one.

## Example:
```nvgt
#pragma console
void main() {
	network server, client;
	server.setup_local_server(28090, 1, 10);
	client.setup_client(1, 1);
	client.connect("127.0.0.1", 28090);
	timer t;
	while (t.elapsed < 5000) {
		client.request();
		const network_event@ e = server.request();
		if (e.type != event_connect) {
			wait(5);
			continue;
		}
		println(server.get_peer_address(e.peer_id)); // 127.0.0.1
		return;
	}
}
```
