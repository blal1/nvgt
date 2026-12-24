# message
The contents of the message that was received.

`const string network_event::message;`

## Remarks:
This is exactly the string that the other end sent, and can contain any bytes. It is empty for every type of event but event_receive, though a received message can be empty as well.

Anybody can send anything to a server, so check the contents before using them.
