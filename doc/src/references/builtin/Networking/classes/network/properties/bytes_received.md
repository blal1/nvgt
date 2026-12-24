# bytes_received
The number of bytes this network object has received since being set up.

`const uint network::bytes_received;`

## Remarks:
This counts everything ENet receives, including its own confirmations and headers, not only the messages. If the object isn't set up the value is 4294967295.

As this is a 32 bit value, it starts again from 0 after 4 GiB.
