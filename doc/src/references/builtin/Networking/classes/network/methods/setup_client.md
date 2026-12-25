# setup_client
Set up the network object as a client, which can connect to servers.

`bool network::setup_client(uint8 max_channels, uint16 max_peers);`

## Arguments:
* uint8 max_channels: the number of channels, from 1 to 255. Use the same number as the server.
* uint16 max_peers: how many servers this object can be connected to at the same time, normally 1. The maximum is 4095.

## Returns:
bool: true on success, false if the object is already set up or the socket could not be created.

## Remarks:
This doesn't connect to anything yet, that is what connect() is for. A client can't accept incoming connections.

To use an object that has already been set up again, call destroy() first.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.
