# set_bandwidth_limits
Set how much data per second this object may receive and send.

`void network::set_bandwidth_limits(uint max_incoming_bytes_per_second, uint max_outgoing_bytes_per_second);`

## Arguments:
* uint max_incoming_bytes_per_second: the incoming limit in bytes per second, or 0 for no fixed limit.
* uint max_outgoing_bytes_per_second: the outgoing limit in bytes per second, or 0 for no fixed limit.

## Remarks:
The limits apply to the whole object, all of its peers together. Call this after one of the setup methods: before that it does nothing, and each new setup starts without limits.

ENet uses the limits to decide how much may be on its way at a time and, when there is too much, drops unreliable messages before they are sent. Reliable messages are delayed rather than dropped. The incoming limit works by telling the peers how fast they may send, so it relies on their cooperation and isn't a protection against an attacker.

Even without fixed limits, ENet sends fewer unreliable messages to a peer whose connection is getting slower. Most games never need this method.
