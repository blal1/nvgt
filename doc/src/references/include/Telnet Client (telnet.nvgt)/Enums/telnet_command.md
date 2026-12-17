# telnet_command

Enumeration of telnet protocol command bytes as defined in RFC 854.

```nvgt
enum telnet_command {
    TELNET_COMMAND_SE = 240,
    TELNET_COMMAND_NOP = 241,
    TELNET_COMMAND_DM = 242,
    TELNET_COMMAND_BRK = 243,
    TELNET_COMMAND_IP = 244,
    TELNET_COMMAND_AO = 245,
    TELNET_COMMAND_AYT = 246,
    TELNET_COMMAND_EC = 247,
    TELNET_COMMAND_EL = 248,
    TELNET_COMMAND_GA = 249,
    TELNET_COMMAND_SB = 250,
    TELNET_COMMAND_WILL = 251,
    TELNET_COMMAND_WONT = 252,
    TELNET_COMMAND_DO = 253,
    TELNET_COMMAND_DONT = 254,
    TELNET_COMMAND_IAC = 255
}
```

## Values

| Constant | Value | Description |
|----------|-------|-------------|
| TELNET_COMMAND_SE | 240 | End of subnegotiation parameters |
| TELNET_COMMAND_NOP | 241 | No operation |
| TELNET_COMMAND_DM | 242 | Data Mark (for Synch) |
| TELNET_COMMAND_BRK | 243 | Break |
| TELNET_COMMAND_IP | 244 | Interrupt Process |
| TELNET_COMMAND_AO | 245 | Abort Output |
| TELNET_COMMAND_AYT | 246 | Are You There |
| TELNET_COMMAND_EC | 247 | Erase Character |
| TELNET_COMMAND_EL | 248 | Erase Line |
| TELNET_COMMAND_GA | 249 | Go Ahead |
| TELNET_COMMAND_SB | 250 | Begin subnegotiation |
| TELNET_COMMAND_WILL | 251 | Sender wants to enable option |
| TELNET_COMMAND_WONT | 252 | Sender refuses to enable option |
| TELNET_COMMAND_DO | 253 | Sender wants receiver to enable option |
| TELNET_COMMAND_DONT | 254 | Sender wants receiver to disable option |
| TELNET_COMMAND_IAC | 255 | Interpret As Command escape byte |

## Remarks

All telnet commands are preceded by the IAC (255) byte. When you need to send a literal 255 in data, you must escape it by sending IAC IAC (255 255).

The negotiation commands (WILL, WONT, DO, DONT) are followed by a single option byte identifying which telnet option is being negotiated.

The subnegotiation sequence uses SB to begin and SE to end: IAC SB <option> <parameters...> IAC SE.

## Example

```nvgt
#include "telnet.nvgt"

void handle_command(const uint8 cmd) {
    switch (cmd) {
        case TELNET_COMMAND_AYT:
            println("Server asked: Are You There?");
            // Typically respond with a visible message
            break;
        case TELNET_COMMAND_NOP:
            println("Received NOP (keep-alive)");
            break;
        case TELNET_COMMAND_GA:
            println("Server said: Go Ahead");
            break;
        default:
            println("Unknown command: " + cmd);
    }
}
```
