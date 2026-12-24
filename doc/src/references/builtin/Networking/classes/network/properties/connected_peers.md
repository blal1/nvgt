# connected_peers
The number of peers currently connected.

`const uint64 network::connected_peers;`

## Remarks:
A peer that is being disconnected counts until the disconnection is complete. If the object isn't set up the value is 18446744073709551615, the largest uint64, so check the active property first if that is possible.
