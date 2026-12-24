# send_immediately
Whether each message is sent the moment one of the send methods is called. The default is true.

`bool network::send_immediately;`

## Remarks:
If this is false, messages are collected until the next call to request() or flush(). Those for the same peer can then share a packet, which saves the headers of all but one. A server that sends many small messages per frame benefits from this. As request() is normally called every frame, the delay is one frame at most.

## Example:
```NVGT
void main() {
	network server;
	if (!server.setup_local_server(12345, 2, 10)) return;
	server.send_immediately = false;
	timer elapsed;
	while (elapsed.elapsed < 10000) {
		while (server.request().type != event_none) {}
		for (uint i = 0; i < 20; i++) server.send_unreliable(0, "object " + i + " has moved", 1);
		server.flush(); // The 20 messages leave together.
		wait(50);
	}
	server.destroy();
}
```
