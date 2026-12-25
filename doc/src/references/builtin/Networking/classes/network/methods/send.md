# send
Send a message to a peer, or to all of them.

`bool network::send(uint64 peer_id, const string&in message, uint8 channel, bool reliable = true);`

## Arguments:
* uint64 peer_id: the ID of the peer to send to, or 0 to send to every connected peer. On a client, use the ID that connect() returned.
* const string&in message: the message, which may contain any bytes, including null characters.
* uint8 channel: the channel to send on, from 0 to one less than the number of channels given to the setup method.
* bool reliable = true: whether the message is sent again if it gets lost.

## Returns:
bool: true if the message was accepted for sending, false if there is no such peer, if its connection hasn't been made yet, if the channel doesn't exist, or if the object isn't set up.

## Remarks:
A return value of true doesn't mean that the message has arrived, not even for a reliable one, only that it will be sent. When sending to peer 0 the result is true even if nobody is connected.

A client can't send anything before its event_connect has arrived.

See the network class for when to use reliable and unreliable messages, and for what channels do.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	network server;
	if (!server.setup_local_server(12345, 3, 10)) return;
	timer elapsed, tick;
	uint count = 0;
	while (elapsed.elapsed < 30000) {
		const network_event@ e = server.request(5);
		// Everybody must know that somebody arrived, so this one is reliable.
		if (e.type == event_connect) server.send(0, "JOIN " + e.peer_id, 0);
		if (tick.elapsed >= 100) {
			tick.restart();
			count++;
			// Another will follow in a tenth of a second, so losing one doesn't matter.
			server.send(0, "TICK " + count, 1, false);
		}
	}
	server.destroy();
}
```
