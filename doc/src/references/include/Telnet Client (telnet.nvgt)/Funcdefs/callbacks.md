# Telnet Callback Funcdefs

Function definitions for TelnetHandler callbacks.

## command_callback

```nvgt
funcdef void command_callback(const uint8);
```

Called when a telnet command (NOP, Break, AYT, etc.) is received.

### Parameters
- const uint8: The command byte (see telnet_command enum)

---

## data_callback

```nvgt
funcdef void data_callback(const uint8[]@);
```

Called when ordinary (non-command) data is received.

### Parameters
- const uint8[]@: Array of received data bytes

---

## negotiation_callback

```nvgt
funcdef void negotiation_callback(const telnet_negotiation&);
```

Called when a negotiation request (WILL/WONT/DO/DONT) is received.

### Parameters
- const telnet_negotiation&: Reference to the negotiation details

---

## subnegotiation_callback

```nvgt
funcdef void subnegotiation_callback(const uint8[]@);
```

Called when subnegotiation data (between SB and SE) is received.

### Parameters
- const uint8[]@: The subnegotiation data (including option byte)

---

## send_callback

```nvgt
funcdef void send_callback(const uint8[]@);
```

Called when the handler needs to send data to the remote peer.

### Parameters
- const uint8[]@: Array of bytes to send through the network

## Example

```nvgt
#include "telnet.nvgt"

// Implement all required callbacks
void my_command_handler(const uint8 cmd) {
    println("Command: " + cmd);
}

void my_data_handler(const uint8[]@ data) {
    println("Received " + data.length() + " bytes of data");
}

void my_negotiation_handler(const telnet_negotiation& neg) {
    println("Negotiation: request=" + neg.request + " option=" + neg.option);
}

void my_subneg_handler(const uint8[]@ data) {
    println("Subnegotiation: " + data.length() + " bytes");
}

void my_send_handler(const uint8[]@ data) {
    // Send data through your network layer
    println("Sending: " + data.length() + " bytes");
}

void main() {
    TelnetHandler handler(
        my_command_handler,
        my_negotiation_handler,
        my_subneg_handler,
        my_data_handler,
        my_send_handler
    );
    
    alert("Ready", "Telnet handler configured");
}
```
