# telnet_negotiation
A negotiation that was received, as passed to the negotiation callback of a TelnetHandler.

## Properties:
* uint8 request: what the other end says, one of the four values below.
* uint8 option: the number of the option that it is about.

## Remarks:
The request is one of these values of the telnet_command enum:
* TELNET_COMMAND_WILL (251): the other end wants to turn on the option at its side.
* TELNET_COMMAND_WONT (252): the other end refuses the option, or has turned it off.
* TELNET_COMMAND_DO (253): the other end wants you to turn on the option at your side.
* TELNET_COMMAND_DONT (254): the other end wants you to turn off the option, or refuses your offer.

Some common options:
* 1: echo. The server sends back what is typed. Servers also turn this on to tell the client to hide a password.
* 3: suppress go ahead. No "go ahead" command is sent after each output.
* 5: status.
* 24: terminal type.
* 31: window size.
* 32: terminal speed.
* 34: line mode.

## Example:
```NVGT
#include "telnet.nvgt"
TelnetHandler@ handler;
// Accepts that the server echoes, and refuses everything else.
void on_negotiation(const telnet_negotiation& n) {
	if (n.request == TELNET_COMMAND_WILL) {
		if (n.option == 1) handler.send_do(1);
		else handler.send_dont(n.option);
	} else if (n.request == TELNET_COMMAND_DO) handler.send_wont(n.option);
}
```
