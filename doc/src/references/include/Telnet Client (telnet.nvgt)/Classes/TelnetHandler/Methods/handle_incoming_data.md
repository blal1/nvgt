# handle_incoming_data

Processes incoming network data through the telnet protocol parser.

```nvgt
void TelnetHandler::handle_incoming_data(const uint8[]@ data);
```

## Arguments

- const uint8[]@ data: The raw bytes received from the network

## Remarks

This method parses the incoming data according to the telnet protocol. It identifies commands, negotiations, subnegotiations, and ordinary data, dispatching each to the appropriate callback.

The parser maintains internal state across calls, correctly handling telnet sequences that span multiple data packets.

After parsing, the following callbacks may be invoked:
- **command_callback**: Once per command received
- **negotiation_callback**: Once per WILL/WONT/DO/DONT sequence
- **subnegotiation_callback**: Once per complete SB...SE sequence
- **data_callback**: Once with all ordinary data accumulated in this call

If the data array is empty, the method returns immediately without invoking any callbacks.

## Example

```nvgt
#include "telnet.nvgt"

TelnetHandler@ handler;

// In your network receive loop:
void process_network_data() {
    uint8[] buffer;
    // ... receive data into buffer from your network layer ...
    
    if (buffer.length() > 0) {
        handler.handle_incoming_data(buffer);
    }
}
```
