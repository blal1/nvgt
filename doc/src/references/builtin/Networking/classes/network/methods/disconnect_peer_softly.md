# disconnect_peer_softly
Disconnect a peer once every message already queued for it has been sent.

`bool network::disconnect_peer_softly(uint64 peer_id);`

## Arguments:
* uint64 peer_id: the ID of the peer to disconnect.

## Returns:
bool: true if the peer is being disconnected, false if there is no such peer or the object isn't set up.

## Remarks:
Use this to tell a peer why it is being disconnected. Send the message reliably, then call this method.

The ID stops working for sending at once, but the disconnection itself takes place during later calls to request(), so keep calling it. An event_disconnect with the peer's ID arrives when the disconnection is complete. Until then the peer may still send messages, which request() returns as usual. A server should therefore ignore messages from peers that it has already removed from its list.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void kick(network@ server, uint64 peer_id, const string&in reason) {
	server.send_reliable(peer_id, "KICK " + reason, 0);
	server.disconnect_peer_softly(peer_id);
}
void main() {
	network server;
	if (!server.setup_local_server(12345, 2, 10)) return;
	timer elapsed;
	while (elapsed.elapsed < 30000) {
		const network_event@ e = server.request(10);
		// This server refuses everybody.
		if (e.type == event_connect) kick(server, e.peer_id, "The server is closed.");
	}
	server.destroy();
}
```
