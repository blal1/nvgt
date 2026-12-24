# network_event_type
The types of event that the request() method of the network class can return.

## Values:
* event_none (0): nothing has happened.
* event_connect (1): a connection has been made.
* event_receive (2): a message has arrived from a peer.
* event_disconnect (3): a connection has ended, or a client could not connect.
* event_disconnect_timeout (4): a peer has stopped answering.

## Remarks:
The type of an event is in the `type` property of the `network_event` that request() returns.

By default a peer that has stopped answering is reported as a regular event_disconnect. To receive event_disconnect_timeout in that case, set the `receive_timeout_event` property of the network object to true.

## Example:
```NVGT
void main() {
	network net;
	net.setup_client(2, 1);
	net.connect("127.0.0.1", 12345);
	bool running = true;
	while (running) {
		const network_event@ e = net.request(10); // The handle must be const.
		switch (e.type) {
			case event_none:
				break;
			case event_connect:
				alert("Connected", "Connected to peer " + e.peer_id);
				break;
			case event_receive:
				alert("Message", e.message);
				break;
			case event_disconnect:
				alert("Disconnected", "The connection has ended, or could not be made.");
				running = false;
				break;
		}
	}
	net.destroy();
}
```
