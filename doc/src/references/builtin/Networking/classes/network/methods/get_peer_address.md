# get_peer_address
Get the IP address of a peer.

`string network::get_peer_address(uint64 peer_id) const;`

## Arguments:
* uint64 peer_id: the ID of the peer to check.

## Returns:
string: the IP address, such as `203.0.113.5`, or an empty string if there is no such peer or its address could not be converted to text.

## Remarks:
The port isn't included. Ask for the address when the peer connects and store it if it is needed later, because by the time an event_disconnect arrives the peer is no longer known.

Several players can share one address, for example when they live in the same house, and the address of a player can change from one day to the next. Keep that in mind before banning one.

IPv6 addresses of more than 31 characters don't currently fit, and give an empty string.
