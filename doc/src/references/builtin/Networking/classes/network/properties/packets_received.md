# packets_received
The number of UDP packets this network object has received since being set up.

`const uint network::packets_received;`

## Remarks:
This isn't the number of messages. ENet puts several small messages into one packet when it can, splits large ones, and exchanges packets of its own to confirm messages and keep connections alive. If the object isn't set up the value is 4294967295.
