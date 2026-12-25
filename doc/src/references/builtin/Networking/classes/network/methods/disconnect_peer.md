# disconnect_peer
Disconnect a peer, dropping any messages to it that haven't been sent yet.

`bool network::disconnect_peer(uint64 peer_id);`

## Arguments:
* uint64 peer_id: the ID of the peer to disconnect.

## Returns:
bool: true if the peer is being disconnected, false if there is no such peer or the object isn't set up.

## Remarks:
The peer is told about the disconnection, and gets an event_disconnect. The notification is sent again if it gets lost, so keep calling request() afterwards. Once the peer has confirmed it, or has failed to answer, this end gets an event_disconnect with the peer's ID too.

The ID stops working for sending at once, without waiting for that event.

To send a last message first, such as the reason for a kick, use disconnect_peer_softly(). To close a connection without waiting for anything, use disconnect_peer_forcefully().

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
