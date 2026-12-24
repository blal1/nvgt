# send_subnegotiation_data
Send the details of an option that both ends have agreed on.

`void TelnetHandler::send_subnegotiation_data(const uint8[]@ data);`

## Arguments:
* const uint8[]@ data: the number of the option followed by its details, whose format depends on the option.

## Remarks:
This sends IAC SB, the data and IAC SE. The data is sent as it is: if it contains the byte 255, add that byte twice, as otherwise the other end takes it for the beginning of a command.

## Example:
```NVGT
#include "telnet.nvgt"
// Adds a byte, doubled if it is 255.
void add_escaped(uint8[]@ data, uint8 value) {
	data.insert_last(value);
	if (value == 255) data.insert_last(value);
}
// Option 31 tells the server the size of the window, in two bytes each for the width and the height.
void send_window_size(TelnetHandler@ handler, uint16 width, uint16 height) {
	uint8[] data = {31};
	add_escaped(data, width >> 8);
	add_escaped(data, width & 255);
	add_escaped(data, height >> 8);
	add_escaped(data, height & 255);
	handler.send_subnegotiation_data(data);
}
```
