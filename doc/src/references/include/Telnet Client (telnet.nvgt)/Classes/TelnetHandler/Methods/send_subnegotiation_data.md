# send_subnegotiation_data
Send the details of an option that both ends have agreed on.

`void TelnetHandler::send_subnegotiation_data(const uint8[]@ data);`

## Arguments:
* const uint8[]@ data: the number of the option followed by its details, whose format depends on the option.

## Remarks:
This sends IAC SB, the data and IAC SE. If the data contains the byte 255, it is sent twice, as the protocol requires, so don't double it yourself.

## Example:
```NVGT
#include "telnet.nvgt"
// Option 31 tells the server the size of the window, in two bytes each for the width and the height.
void send_window_size(TelnetHandler@ handler, uint16 width, uint16 height) {
	uint8[] data = {31, uint8(width >> 8), uint8(width & 255), uint8(height >> 8), uint8(height & 255)};
	handler.send_subnegotiation_data(data);
}
```
