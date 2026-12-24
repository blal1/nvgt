# handle_incoming_data
Parse data that has been received, and call the callbacks for what is in it.

`void TelnetHandler::handle_incoming_data(const uint8[]@ data);`

## Arguments:
* const uint8[]@ data: the bytes that were received from the network. If the array is empty nothing happens.

## Remarks:
All of the data is parsed first. Then the callbacks are called in this order, whatever the order in the data was:
* the command callback, once for each command.
* the negotiation callback, once for each negotiation.
* the subnegotiation callback, once for each complete subnegotiation.
* the data callback, once with all of the ordinary data together, if there was any.

The parser remembers between calls what it was in the middle of, but two cases aren't handled correctly: a negotiation whose option byte hasn't arrived yet, and a subnegotiation that is spread over several calls.
