# Telnet Callback Funcdefs
The types of the functions that the constructor of TelnetHandler takes. See TelnetHandler for an example that uses all of them.

1. `funcdef void command_callback(const uint8);`
2. `funcdef void negotiation_callback(const telnet_negotiation&);`
3. `funcdef void subnegotiation_callback(const uint8[]@);`
4. `funcdef void data_callback(const uint8[]@);`
5. `funcdef void send_callback(const uint8[]@);`

## Arguments:
* const uint8 (1): the command, a value of the telnet_command enum.
* const telnet_negotiation& (2): what the other end wants, and which option it is about.
* const uint8[]@ (3): the contents of the subnegotiation, beginning with the number of the option.
* const uint8[]@ (4): the bytes of the text that was received.
* const uint8[]@ (5): the bytes to send over the connection.

## Remarks:
A negotiation callback must answer WILL and DO as described on the main page of this section. The send callback must send all of the bytes, in the order in which it is called.
