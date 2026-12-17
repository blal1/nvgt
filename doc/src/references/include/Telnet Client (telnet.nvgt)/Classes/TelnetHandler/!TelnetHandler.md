# TelnetHandler

The main telnet protocol handler class.

```nvgt
shared final class TelnetHandler {
    explicit TelnetHandler(
        const command_callback@ command_cb,
        const negotiation_callback@ negotiation_cb,
        const subnegotiation_callback@ subnegotiation_cb,
        const data_callback@ data_cb,
        const send_callback@ send_cb
    );
    
    void handle_incoming_data(const uint8[]@ data);
    
    void send_nop();
    void send_dm();
    void send_break();
    void send_ip();
    void send_ao();
    void send_ayt();
    void send_ec();
    void send_el();
    void send_ga();
    void send_will(const uint8 option);
    void send_wont(const uint8 option);
    void send_do(const uint8 option);
    void send_dont(const uint8 option);
    void send_iac();
    void send_subnegotiation_data(const uint8[]@ data);
}
```

## Constructor

The constructor requires all five callbacks to be provided. An assertion failure occurs if any callback is null.

### Parameters

- command_callback@ command_cb: Called when a telnet command is received
- negotiation_callback@ negotiation_cb: Called when a negotiation request is received
- subnegotiation_callback@ subnegotiation_cb: Called when subnegotiation data is received
- data_callback@ data_cb: Called when ordinary data is received
- send_callback@ send_cb: Called when the handler needs to send data

## Methods

### Data Processing

| Method | Description |
|--------|-------------|
| handle_incoming_data | Process incoming network data through the telnet protocol parser |

### Sending Commands

| Method | Description |
|--------|-------------|
| send_nop | Send No Operation command |
| send_dm | Send Data Mark command |
| send_break | Send Break command |
| send_ip | Send Interrupt Process command |
| send_ao | Send Abort Output command |
| send_ayt | Send Are You There command |
| send_ec | Send Erase Character command |
| send_el | Send Erase Line command |
| send_ga | Send Go Ahead command |
| send_iac | Send escaped IAC (literal 255 byte) |

### Negotiations

| Method | Description |
|--------|-------------|
| send_will | Offer to enable an option |
| send_wont | Refuse to enable an option |
| send_do | Request remote to enable an option |
| send_dont | Request remote to disable an option |
| send_subnegotiation_data | Send subnegotiation parameters |

## Remarks

This class is `final` and cannot be inherited. All network I/O is handled through callbacks, making the handler transport-agnostic.

The handler maintains internal state to correctly parse multi-byte telnet sequences that may span multiple calls to `handle_incoming_data`.

## Example

```nvgt
#include "telnet.nvgt"

TelnetHandler@ telnet;
network@ sock;  // Your network connection

void on_command(const uint8 cmd) {
    if (cmd == TELNET_COMMAND_AYT) {
        // Respond to "Are You There" with a visible message
        uint8[] response = {0x59, 0x65, 0x73, 0x0D, 0x0A};  // "Yes\r\n"
        telnet.send_subnegotiation_data(response);
    }
}

void on_data(const uint8[]@ data) {
    // Process received text data
    string text;
    for (uint i = 0; i < data.length(); i++) {
        text += chr(data[i]);
    }
    println("Received: " + text);
}

void on_negotiation(const telnet_negotiation& neg) {
    // Simple policy: refuse all options
    if (neg.request == TELNET_COMMAND_DO) {
        telnet.send_wont(neg.option);
    } else if (neg.request == TELNET_COMMAND_WILL) {
        telnet.send_dont(neg.option);
    }
}

void on_subnegotiation(const uint8[]@ data) {
    // Handle subnegotiation data
}

void on_send(const uint8[]@ data) {
    // Send through network
    // sock.send(data);
}

void main() {
    @telnet = TelnetHandler(on_command, on_negotiation, on_subnegotiation, on_data, on_send);
    
    // Main loop would receive data from network and pass to handler
    // telnet.handle_incoming_data(received_data);
}
```
