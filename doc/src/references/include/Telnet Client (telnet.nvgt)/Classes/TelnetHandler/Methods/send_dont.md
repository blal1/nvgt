# send_dont
Ask the other end to turn off an option, or refuse its offer to turn one on.

`void TelnetHandler::send_dont(const uint8 option);`

## Arguments:
* const uint8 option: the number of the option.

## Remarks:
This sends IAC DONT and the option. If the option was on, the other end must turn it off and confirm that with WONT.

Use this to answer a WILL for an option that you don't want, and to confirm a WONT for an option that was on.
