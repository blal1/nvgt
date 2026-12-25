# disconnect_peer_forcefully
Disconnect a peer immediately, without waiting for it to confirm.

`bool network::disconnect_peer_forcefully(uint64 peer_id);`

## Arguments:
* uint64 peer_id: the ID of the peer to disconnect.

## Returns:
bool: true on success, false if there is no such peer or the object isn't set up.

## Remarks:
One notification is sent to the peer, but it isn't repeated if it gets lost. In that case the peer only notices when its connection times out. Messages that haven't been sent yet are dropped.

Unlike with disconnect_peer() and disconnect_peer_softly(), request() doesn't return an event_disconnect for this peer afterwards. Do any cleaning up, such as removing the player from a list, right after calling this method.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
