# receive_timeout_event
Whether a peer that stopped answering is reported as event_disconnect_timeout rather than event_disconnect. The default is false.

`bool network::receive_timeout_event;`

## Remarks:
With the default, a lost connection and a deliberate disconnection look the same. Set this to true to tell them apart, for example to announce that a player has lost their connection rather than left, or to reconnect automatically.

If this is true, handle both events. Code that only checks for event_disconnect will miss every timeout.

## Example:
```NVGT
void main() {
	network net;
	net.receive_timeout_event = true;
	net.setup_client(2, 1);
	net.connect("127.0.0.1", 12345);
	string result;
	while (result.empty()) {
		const network_event@ e = net.request(10);
		if (e.type == event_disconnect) result = "The server closed the connection.";
		else if (e.type == event_disconnect_timeout) result = "The server doesn't answer.";
	}
	alert("Disconnected", result);
	net.destroy();
}
```
