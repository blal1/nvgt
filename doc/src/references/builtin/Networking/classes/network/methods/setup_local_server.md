# setup_local_server
Set up the network object as a server that only programs on the same computer can connect to.

`bool network::setup_local_server(uint16 port, uint8 max_channels, uint16 max_peers);`

## Arguments:
* uint16 port: the UDP port to listen on.
* uint8 max_channels: the number of channels, from 1 to 255. Clients should use the same number.
* uint16 max_peers: how many clients can be connected at the same time. The maximum is 4095.

## Returns:
bool: true on success, false if the object is already set up or the port could not be opened, for example because another program is using it.

## Remarks:
The server listens on the loopback address, 127.0.0.1 or ::1 if IPV6enabled is true, so clients should connect to that address. This is useful for testing, and for programs that talk to each other on one computer. To accept connections from other computers use setup_server().

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
