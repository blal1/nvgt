# send_unreliable
Send a message once, without making sure that it arrives.

`bool network::send_unreliable(uint64 peer_id, const string&in message, uint8 channel);`

## Arguments:
* uint64 peer_id: the ID of the peer to send to, or 0 to send to every connected peer. On a client, use the ID that connect() returned.
* const string&in message: the message to send.
* uint8 channel: the channel to send on, from 0 to one less than the number of channels given to the setup method.

## Returns:
bool: true if the message was accepted for sending, false otherwise.

## Remarks:
This is the same as calling send() with the reliable argument set to false.

Because any of these messages can get lost, each should make sense on its own. Send "the player is at 10, 5" rather than "the player took one step north".

A message that is too large for one packet, somewhat above 1300 bytes, is sent reliably instead.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
