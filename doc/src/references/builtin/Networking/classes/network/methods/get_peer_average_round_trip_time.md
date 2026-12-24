# get_peer_average_round_trip_time
Get the average time that a message takes to reach a peer and be confirmed, usually called the ping.

`uint network::get_peer_average_round_trip_time(uint64 peer_id) const;`

## Arguments:
* uint64 peer_id: the ID of the peer to check.

## Returns:
uint: the average round trip time in milliseconds, or 4294967295 if there is no such peer or the object isn't set up.

## Remarks:
ENet measures this by itself from the confirmations it receives. The value is a guess at first, and settles after a few seconds of being connected.

The value is an average, so it changes gradually. A single message takes roughly half of it to arrive.

In BGT this method returned a double and gave -1 on failure. Here the return type is unsigned, so compare with `uint(-1)` instead.

## Example:
```NVGT
string describe_ping(network@ net, uint64 peer_id) {
	uint ping = net.get_peer_average_round_trip_time(peer_id);
	if (ping == uint(-1)) return "not connected";
	return ping + " milliseconds";
}
void main() {
	network net;
	alert("Ping", describe_ping(net, 1)); // Not connected, as the object isn't even set up.
}
```
