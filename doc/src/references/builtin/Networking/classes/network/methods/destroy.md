# destroy
Close every connection and free the resources of the network object.

`void network::destroy(bool flush = true);`

## Arguments:
* bool flush = true: whether to tell the connected peers that the connection is closing. If false they aren't told, and only notice when the connection times out.

## Remarks:
The notification is sent once and destroy() doesn't wait for an answer, so it may get lost like any other packet. To be sure that a last message arrives, send it, call disconnect_peer_softly(), and keep calling request() until the event_disconnect for that peer arrives or a second or two have passed.

Events that request() hasn't returned yet are discarded. Afterwards the object can be set up again, as a client or as a server. Peer IDs then start again from 1 and the byte and packet counts from 0, but options stored in the object, such as keep_alive_time, IPV6enabled, receive_timeout_event and send_immediately, keep their values.

An object that is no longer referenced destroys itself, as if destroy() had been called.
