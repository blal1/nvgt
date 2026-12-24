# send_will
Offer to turn on an option at this end, or agree to a request to do so.

`void TelnetHandler::send_will(const uint8 option);`

## Arguments:
* const uint8 option: the number of the option.

## Remarks:
This sends IAC WILL and the option. The other end answers with DO if it agrees or DONT if it doesn't. If this is itself the answer to a DO, no further answer follows.

See telnet_negotiation for the numbers of some common options.
