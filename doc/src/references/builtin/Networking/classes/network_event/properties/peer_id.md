# peer_id
The ID of the peer that the event is about.

`const uint64 network_event::peer_id;`

## Remarks:
On a server this is the client that connected, disconnected or sent the message. On a client it is the ID that connect() returned. It is 0 for event_none.
