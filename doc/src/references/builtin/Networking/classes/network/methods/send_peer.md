# send_peer
Send a message to a peer given by the address of its internal ENet structure rather than by its ID.

1. `bool network::send_peer(uint64 peer_pointer, const string&in message, uint8 channel, bool reliable = true);`
2. `bool network::send_reliable_peer(uint64 peer_pointer, const string&in message, uint8 channel);`
3. `bool network::send_unreliable_peer(uint64 peer_pointer, const string&in message, uint8 channel);`

## Arguments:
* uint64 peer_pointer: the memory address of the peer's ENet structure. This isn't a peer ID.
* const string&in message: the message to send.
* uint8 channel: the channel to send on, from 0 to one less than the number of channels given to the setup method.
* bool reliable = true (1): whether the message is sent again if it gets lost.

## Returns:
bool: true if the message was accepted for sending, false otherwise. An address that isn't one of this object's peers gives false.

## Remarks:
Nothing in NVGT currently gives a script such an address, so there is no reason to call these methods. Use send(), send_reliable() and send_unreliable(), which take the peer IDs that events and connect() provide.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
