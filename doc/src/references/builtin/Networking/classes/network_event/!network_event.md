# network_event
Something that happened on a network object, as returned by its request() method.

`network_event();`

## Remarks:
The type property says what happened, and decides which of the others mean something:
* event_none: nothing happened. The other properties are 0 or empty.
* event_connect: a connection has been made. peer_id is the new peer.
* event_receive: a message has arrived. peer_id is the sender, channel is the channel it was sent on, and message is its contents.
* event_disconnect and event_disconnect_timeout: a connection has ended. peer_id is the peer that is gone.

As request() returns a `const network_event@`, a variable for it must be declared with const, as `const network_event@ e = net.request();`. Without const the script doesn't compile. In the same way, a function that receives an event takes a `const network_event@` parameter.

The event is a separate object that stays valid, so it can be stored in order to be handled later.

## Example:
```NVGT
string describe(const network_event@ e) {
	switch (e.type) {
		case event_connect: return "Peer " + e.peer_id + " has connected.";
		case event_receive: return "Peer " + e.peer_id + " sent " + e.message.length() + " bytes on channel " + e.channel + ".";
		case event_disconnect:
		case event_disconnect_timeout: return "Peer " + e.peer_id + " is gone.";
	}
	return "Nothing happened.";
}
void main() {
	network net;
	const network_event@ e = net.request();
	alert("Event", describe(e)); // Nothing happened, as the object isn't set up.
}
```
