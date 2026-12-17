# network_event_type
Event types returned by the network class when polling for events.

## Values:
* event_none (0): No event is available at this time.
* event_connect (1): A peer has connected.
* event_disconnect (3): A peer has disconnected normally.
* event_disconnect_timeout (4): A peer has disconnected due to a timeout.
* event_receive (2): A message has been received from a peer.

## Remarks:
These values indicate what kind of network event has occurred when calling `network::request()`. The event type is accessible through the `type` property of the returned `network_event` object.

By default, timeout disconnections are reported as regular `event_disconnect` events. To receive separate `event_disconnect_timeout` events, set the `receive_timeout_event` property of the network object to true.

## Example:
```NVGT
void main() {
	network net;
	net.setup_client(2, 1);
	net.connect("localhost", 12345);
	
	// Poll for events
	while (true) {
		network_event@ evt = net.request(100);
		switch (evt.type) {
			case event_none:
				// No event, continue waiting
				break;
			case event_connect:
				alert("Connected", "Connected to peer " + evt.peer_id);
				break;
			case event_disconnect:
				alert("Disconnected", "Peer " + evt.peer_id + " disconnected");
				break;
			case event_receive:
				alert("Message", evt.message);
				break;
		}
		wait(10);
	}
}
```
