# send_do

Sends a DO negotiation to request the remote enable an option.

```nvgt
void TelnetHandler::send_do(const uint8 option);
```

## Arguments

- const uint8 option: The option number to request

## Remarks

Sends the sequence IAC DO <option> to request that the remote peer enable the specified option. The remote should respond with either WILL (accepting) or WONT (refusing).

Also use this in response to a WILL request when you accept the remote enabling an option.

## Example

```nvgt
#include "telnet.nvgt"

void handle_will_request(TelnetHandler@ handler, uint8 option) {
    // Accept ECHO option from server
    if (option == 1) {
        handler.send_do(option);
        println("Server will echo our input");
    } else {
        handler.send_dont(option);
    }
}
```
