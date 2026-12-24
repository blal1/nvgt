# Event Types
The types of event that the request() method of the network class can return, as found in the type property of a network_event. They are the values of the network_event_type enum.

* event_none: nothing has happened.
* event_connect: a connection has been made. On a server a client has connected, and on a client the server has accepted the connection.
* event_receive: a message has arrived from a peer.
* event_disconnect: a connection has ended, or a client could not connect.
* event_disconnect_timeout: a peer has stopped answering. This is only used if the receive_timeout_event property of the network object is true. Otherwise such a peer is reported with event_disconnect.
