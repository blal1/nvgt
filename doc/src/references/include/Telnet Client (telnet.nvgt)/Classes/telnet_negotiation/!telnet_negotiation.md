# telnet_negotiation

A data class that represents a telnet negotiation request.

```nvgt
shared final class telnet_negotiation {
    uint8 request;
    uint8 option;
}
```

## Properties

| Property | Type | Description |
|----------|------|-------------|
| request | uint8 | The negotiation command (WILL, WONT, DO, or DONT) |
| option | uint8 | The option number being negotiated |

## Remarks

This class is passed to the negotiation callback when the remote peer sends a negotiation request. The `request` field indicates what kind of negotiation it is:

- **WILL** (251): The remote peer wants to enable the specified option
- **WONT** (252): The remote peer refuses or is disabling the option
- **DO** (253): The remote peer wants you to enable the specified option
- **DONT** (254): The remote peer wants you to disable the specified option

Common telnet options include:

| Option | Value | Description |
|--------|-------|-------------|
| ECHO | 1 | Echo received characters back |
| SUPPRESS_GO_AHEAD | 3 | Suppress GA signals |
| STATUS | 5 | Status inquiry |
| TERMINAL_TYPE | 24 | Terminal type negotiation |
| WINDOW_SIZE | 31 | Window size (NAWS) |
| TERMINAL_SPEED | 32 | Terminal speed |
| LINEMODE | 34 | Line editing mode |

## Example

```nvgt
#include "telnet.nvgt"

TelnetHandler@ handler;

void handle_negotiation(const telnet_negotiation& neg) {
    string req_name;
    switch (neg.request) {
        case TELNET_COMMAND_WILL: req_name = "WILL"; break;
        case TELNET_COMMAND_WONT: req_name = "WONT"; break;
        case TELNET_COMMAND_DO: req_name = "DO"; break;
        case TELNET_COMMAND_DONT: req_name = "DONT"; break;
    }
    
    println("Negotiation: " + req_name + " option " + neg.option);
    
    // Example: Accept ECHO option
    if (neg.option == 1) {  // ECHO
        if (neg.request == TELNET_COMMAND_WILL) {
            handler.send_do(1);  // Yes, please echo
        } else if (neg.request == TELNET_COMMAND_DO) {
            handler.send_wont(1);  // We won't echo
        }
    } else {
        // Refuse unknown options
        if (neg.request == TELNET_COMMAND_WILL) {
            handler.send_dont(neg.option);
        } else if (neg.request == TELNET_COMMAND_DO) {
            handler.send_wont(neg.option);
        }
    }
}
```
