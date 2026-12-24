# send_wont
Refuse to turn on an option at this end, or say that it is now off.

`void TelnetHandler::send_wont(const uint8 option);`

## Arguments:
* const uint8 option: the number of the option.

## Remarks:
This sends IAC WONT and the option. Use it to answer a DO for an option that you don't support, and to confirm a DONT for an option that was on. A DONT can't be refused.

## Example:
```NVGT
#include "telnet.nvgt"
void on_do(TelnetHandler@ handler, uint8 option) {
	if (option == 3) handler.send_will(option); // Going without "go ahead" commands is fine.
	else handler.send_wont(option);
}
```
