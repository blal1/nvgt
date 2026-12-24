# send_do
Ask the other end to turn on an option, or accept its offer to do so.

`void TelnetHandler::send_do(const uint8 option);`

## Arguments:
* const uint8 option: the number of the option.

## Remarks:
This sends IAC DO and the option. The other end answers with WILL if it agrees or WONT if it doesn't. If this is itself the answer to a WILL, no further answer follows.

## Example:
```NVGT
#include "telnet.nvgt"
void on_will(TelnetHandler@ handler, uint8 option) {
	if (option == 1) handler.send_do(option); // The server may echo what is typed.
	else handler.send_dont(option);
}
```
