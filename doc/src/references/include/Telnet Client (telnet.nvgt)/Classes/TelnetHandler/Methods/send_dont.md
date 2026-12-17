# send_dont

Sends a DONT negotiation to request the remote disable an option.

```nvgt
void TelnetHandler::send_dont(const uint8 option);
```

## Arguments

- const uint8 option: The option number to disable

## Remarks

Sends the sequence IAC DONT <option> to request that the remote peer disable the specified option or to refuse a WILL offer.

Use this in response to a WILL request when you don't want the remote to enable an option. The remote must acknowledge with WONT.

## Example

```nvgt
#include "telnet.nvgt"

void refuse_all_options(TelnetHandler@ handler, const telnet_negotiation& neg) {
    if (neg.request == TELNET_COMMAND_WILL) {
        // Refuse all remote option offers
        handler.send_dont(neg.option);
    } else if (neg.request == TELNET_COMMAND_DO) {
        // Refuse all requests for us to enable options
        handler.send_wont(neg.option);
    }
}
```
