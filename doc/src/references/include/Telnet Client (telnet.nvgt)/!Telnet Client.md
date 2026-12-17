# Telnet Client (telnet.nvgt)

This include provides a telnet protocol handler (RFC 854) that can be used over any underlying transport (TCP, UDP, QUIC, etc.).

**Important:** This include is located in `nvgt_extra/includes/telnet.nvgt`, not in NVGT's standard `release/include/` directory. You must have the `nvgt_extra` repository or copy this file to your project to use it.

## Overview

The `TelnetHandler` class is a callback-based telnet protocol implementation. It parses incoming data streams according to the telnet protocol, separating commands, negotiations, subnegotiations, and ordinary data into appropriate callback invocations.

## Key Features

- Full RFC 854 telnet protocol support
- Transport-agnostic design (works with any network layer)
- Callback-based architecture for flexible integration
- Support for all standard telnet commands and negotiations
- Subnegotiation handling for extended options

## Important Notes

- All callbacks MUST be set before using the handler; an assertion will fail if any are unset
- Callbacks should execute as quickly as possible; asynchronous execution is not supported
- Data is handled as `uint8[]` arrays, not strings - convert as needed in your application
- The handler is a `final` class and cannot be inherited

## Telnet Protocol Basics

The telnet protocol uses special escape sequences starting with IAC (Interpret As Command, byte 255). Key concepts:

- **Commands**: Single-byte instructions like NOP, Break, Erase Line
- **Negotiations**: WILL/WONT/DO/DONT sequences for enabling/disabling options
- **Subnegotiations**: Extended data for specific options (SB...SE sequences)

## Example

```nvgt
#include "telnet.nvgt"

// Global handler reference
TelnetHandler@ handler;

// Callback implementations
void on_command(const uint8 cmd) {
    println("Received command: " + cmd);
}

void on_data(const uint8[]@ data) {
    // Convert to string for display
    string text;
    for (uint i = 0; i < data.length(); i++) {
        text += chr(data[i]);
    }
    println("Data: " + text);
}

void on_negotiation(const telnet_negotiation& neg) {
    // Respond to negotiation requests
    if (neg.request == TELNET_COMMAND_DO) {
        // Remote wants us to enable an option - refuse for now
        handler.send_wont(neg.option);
    } else if (neg.request == TELNET_COMMAND_WILL) {
        // Remote wants to enable an option - refuse for now
        handler.send_dont(neg.option);
    }
}

void on_subnegotiation(const uint8[]@ data) {
    println("Subnegotiation data received, length: " + data.length());
}

void on_send(const uint8[]@ data) {
    // Send data through your network layer
    // For example: socket.send(data);
    println("Sending " + data.length() + " bytes");
}

void main() {
    // Create the handler with all required callbacks
    @handler = TelnetHandler(
        on_command,
        on_negotiation,
        on_subnegotiation,
        on_data,
        on_send
    );
    
    // When you receive data from the network, pass it to the handler:
    // handler.handle_incoming_data(received_bytes);
    
    // To send telnet commands:
    handler.send_nop();      // Send NOP command
    handler.send_ayt();      // Send "Are You There"
    handler.send_will(1);    // Offer to enable option 1 (ECHO)
    
    alert("Telnet Handler", "Handler initialized successfully!");
}
```

## Negotiation Protocol

When implementing telnet negotiations, follow these rules per RFC 854:

1. If you receive WILL and support the option, reply DO; otherwise reply DONT
2. If you receive DO and want to enable the option, reply WILL; otherwise reply WONT
3. Never refuse to disable an option (always acknowledge WONT/DONT)
4. Only request changes, don't announce current state
5. If already in the requested state, don't send an acknowledgment

## See Also

- RFC 854: Telnet Protocol Specification
- NVGT's network class for TCP/UDP communication
