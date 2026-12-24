# telnet_command
The command bytes of the telnet protocol, as defined in RFC 854.

## Values:
* TELNET_COMMAND_SE (240): the end of a subnegotiation.
* TELNET_COMMAND_NOP (241): no operation.
* TELNET_COMMAND_DM (242): data mark.
* TELNET_COMMAND_BRK (243): break.
* TELNET_COMMAND_IP (244): interrupt process.
* TELNET_COMMAND_AO (245): abort output.
* TELNET_COMMAND_AYT (246): are you there.
* TELNET_COMMAND_EC (247): erase character.
* TELNET_COMMAND_EL (248): erase line.
* TELNET_COMMAND_GA (249): go ahead.
* TELNET_COMMAND_SB (250): the beginning of a subnegotiation.
* TELNET_COMMAND_WILL (251): the sender wants to turn on an option at its side.
* TELNET_COMMAND_WONT (252): the sender refuses to turn on an option, or has turned it off.
* TELNET_COMMAND_DO (253): the sender wants the receiver to turn on an option.
* TELNET_COMMAND_DONT (254): the sender wants the receiver to turn off an option.
* TELNET_COMMAND_IAC (255): interpret as command, the byte that comes before each of the others.

## Remarks:
The byte 255 as part of ordinary data is sent twice, so that it isn't taken for the beginning of a command.

SE, SB, WILL, WONT, DO, DONT and IAC are handled by the TelnetHandler itself. Only the others reach the command callback.
