# send_reliable
Send a message that is sent again until it arrives.

`bool network::send_reliable(uint64 peer_id, const string&in message, uint8 channel);`

## Arguments:
* uint64 peer_id: the ID of the peer to send to, or 0 to send to every connected peer. On a client, use the ID that connect() returned.
* const string&in message: the message to send.
* uint8 channel: the channel to send on, from 0 to one less than the number of channels given to the setup method.

## Returns:
bool: true if the message was accepted for sending, false otherwise.

## Remarks:
This is the same as calling send() with the reliable argument set to true.

Reliable messages on the same channel arrive in the order they were sent. If one gets lost, those after it on that channel wait for it. If the peer can't be reached at all, the connection is dropped and the messages are lost with it.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
