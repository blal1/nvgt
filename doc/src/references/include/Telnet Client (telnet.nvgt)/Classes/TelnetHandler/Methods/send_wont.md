# send_wont

Sends a WONT negotiation to refuse enabling an option.

```nvgt
void TelnetHandler::send_wont(const uint8 option);
```

## Arguments

- const uint8 option: The option number to refuse

## Remarks

Sends the sequence IAC WONT <option> to indicate that you refuse to enable or are disabling the specified option.

Use this in response to a DO request when you don't support or don't want to enable an option. You must also use this to acknowledge a DONT request (you cannot refuse to disable an option).

## Example

```nvgt
#include "telnet.nvgt"

void handle_do_request(TelnetHandler@ handler, uint8 option) {
    // We only support SUPPRESS-GO-AHEAD (option 3)
    if (option == 3) {
        handler.send_will(option);
    } else {
        handler.send_wont(option);
    }
}
```
