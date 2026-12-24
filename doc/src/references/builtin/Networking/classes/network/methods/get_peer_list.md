# get_peer_list
Get the IDs of all known peers.

`uint64[]@ network::get_peer_list() const;`

## Returns:
uint64[]@: an array with the ID of each peer, in no particular order. It is empty if there are none or if the object isn't set up.

## Remarks:
On a client the list also contains servers that it is still trying to connect to. Peers that have been passed to one of the disconnect methods are no longer in it.

A game normally keeps its own list of players and doesn't need this method.

## Example:
```NVGT
void main() {
	network server;
	if (!server.setup_local_server(12345, 1, 10)) return;
	uint64[]@ peers = server.get_peer_list();
	string text = "There are " + peers.length() + " peers.";
	for (uint i = 0; i < peers.length(); i++) text += "\n" + peers[i] + ": " + server.get_peer_address(peers[i]);
	alert("Peers", text);
	server.destroy();
}
```
