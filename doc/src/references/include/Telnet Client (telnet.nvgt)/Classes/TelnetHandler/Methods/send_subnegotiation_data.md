# send_subnegotiation_data

Sends subnegotiation parameters for an option.

```nvgt
void TelnetHandler::send_subnegotiation_data(const uint8[]@ data);
```

## Arguments

- const uint8[]@ data: The subnegotiation data to send (option byte + parameters)

## Remarks

Sends a subnegotiation sequence: IAC SB <data...> IAC SE

The data array should start with the option byte followed by any parameters. Any IAC bytes within the data are automatically escaped.

Subnegotiations are used to exchange additional information for options that require more than simple on/off negotiation, such as terminal type or window size.

## Example

```nvgt
#include "telnet.nvgt"

void send_terminal_type(TelnetHandler@ handler) {
    // Terminal type subnegotiation
    // Format: <option=24> <IS=0> <terminal-type>
    uint8[] data;
    data.insert_last(24);  // TERMINAL-TYPE option
    data.insert_last(0);   // IS (sending terminal type)
    
    // Add terminal type string "NVGT"
    string term = "NVGT";
    for (uint i = 0; i < term.length(); i++) {
        data.insert_last(term[i]);
    }
    
    handler.send_subnegotiation_data(data);
}

void send_window_size(TelnetHandler@ handler, int width, int height) {
    // NAWS (Negotiate About Window Size) subnegotiation
    // Format: <option=31> <width-high> <width-low> <height-high> <height-low>
    uint8[] data;
    data.insert_last(31);  // NAWS option
    data.insert_last((width >> 8) & 0xFF);
    data.insert_last(width & 0xFF);
    data.insert_last((height >> 8) & 0xFF);
    data.insert_last(height & 0xFF);
    
    handler.send_subnegotiation_data(data);
}
```
