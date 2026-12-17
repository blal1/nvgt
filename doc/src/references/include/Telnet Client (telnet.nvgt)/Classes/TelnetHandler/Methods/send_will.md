# send_will

Sends a WILL negotiation to offer enabling an option.

```nvgt
void TelnetHandler::send_will(const uint8 option);
```

## Arguments

- const uint8 option: The option number to offer

## Remarks

Sends the sequence IAC WILL <option> to indicate that you want to enable the specified option. The remote peer should respond with either DO (accepting) or DONT (refusing).

Common options:
- 1: ECHO - Echo received characters
- 3: SUPPRESS-GO-AHEAD - Suppress GA signals
- 24: TERMINAL-TYPE - Terminal type negotiation
- 31: NAWS - Window size negotiation

## Example

```nvgt
#include "telnet.nvgt"

void initiate_negotiation(TelnetHandler@ handler) {
    // Offer to suppress go-ahead signals
    handler.send_will(3);
    
    // Offer terminal type negotiation
    handler.send_will(24);
}
```
