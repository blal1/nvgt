# setup_server
Set up the network object as a server that clients can connect to.

`bool network::setup_server(uint16 port, uint8 max_channels, uint16 max_peers);`

## Arguments:
* uint16 port: the UDP port to listen on. Ports below 1024 are usually reserved for well known services.
* uint8 max_channels: the number of channels, from 1 to 255. Clients should use the same number.
* uint16 max_peers: how many clients can be connected at the same time. The maximum is 4095.

## Returns:
bool: true on success, false if the object is already set up or the port could not be opened, for example because another program is using it.

## Remarks:
Always check the result. The most common cause of failure is a second copy of the server that is still running.

The server listens on every network interface of the computer. For players on the internet to reach it, the port must be open for UDP in the firewall, and forwarded if the computer is behind a router.

Once max_peers clients are connected, further ones get no answer, and their attempts to connect time out. To be able to tell them that the server is full, allow a few more peers than there are places in the game, and disconnect the extra ones with a message.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
