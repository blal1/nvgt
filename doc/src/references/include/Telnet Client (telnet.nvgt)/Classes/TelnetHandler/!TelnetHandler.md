# TelnetHandler
Parses incoming telnet data and builds outgoing commands. The include that contains this class doesn't compile at present, see the main page of this section.

`TelnetHandler(const command_callback@ command_cb, const negotiation_callback@ negotiation_cb, const subnegotiation_callback@ subnegotiation_cb, const data_callback@ data_cb, const send_callback@ send_cb);`

## Arguments:
* const command_callback@ command_cb: called for each telnet command that is received.
* const negotiation_callback@ negotiation_cb: called for each WILL, WONT, DO or DONT that is received.
* const subnegotiation_callback@ subnegotiation_cb: called for each complete subnegotiation that is received.
* const data_callback@ data_cb: called with the ordinary text that is received.
* const send_callback@ send_cb: called with bytes that must be sent to the other end.

## Remarks:
Every callback is required. An assertion fails if one of them is null.

The class doesn't have a connection of its own. Pass what a stream_socket receives to handle_incoming_data(), and send the bytes given to send_cb over the same socket. Data is passed as arrays of uint8 rather than strings.

The callbacks run before the method that caused them returns, so they should be quick. The class is final, which means that no other class can inherit from it.

These methods take no arguments and send a single command:
* send_nop: no operation, which can keep a quiet connection alive.
* send_dm: data mark.
* send_break: the break key.
* send_ip: interrupt the running process.
* send_ao: abort the output.
* send_ayt: are you there, which asks the server for some visible sign of life.
* send_ec: erase the last character.
* send_el: erase the current line.
* send_ga: go ahead.
* send_iac: the byte 255 as ordinary data, escaped as two bytes.

There is no method for sending text. Send it over the socket directly, with each byte of 255 doubled.

## Example:
This shows how the class is meant to be used once the include has been repaired.
```NVGT
#include "telnet.nvgt"
stream_socket sock;
TelnetHandler@ telnet;
void on_command(const uint8 command) {
	if (command == TELNET_COMMAND_AYT) sock.send_bytes("Yes\r\n");
}
void on_negotiation(const telnet_negotiation& n) {
	// Refuse every option.
	if (n.request == TELNET_COMMAND_DO) telnet.send_wont(n.option);
	else if (n.request == TELNET_COMMAND_WILL) telnet.send_dont(n.option);
}
void on_subnegotiation(const uint8[]@ data) {
	// Nothing to do, as no option is accepted.
}
void on_data(const uint8[]@ data) {
	string text;
	for (uint i = 0; i < data.length(); i++) text += ascii_to_character(data[i]);
	screen_reader_speak(text, false);
}
void on_send(const uint8[]@ data) {
	string bytes;
	for (uint i = 0; i < data.length(); i++) bytes += ascii_to_character(data[i]);
	sock.send_bytes(bytes);
}
void main() {
	show_window("Telnet");
	sock.connect(socket_address("localhost", 23));
	@telnet = TelnetHandler(on_command, on_negotiation, on_subnegotiation, on_data, on_send);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		timespan no_wait(0);
		if (!sock.poll(no_wait, SOCKET_SELECT_READ)) continue;
		string received = sock.receive_bytes(4096, 0);
		if (received.empty()) break; // The server has closed the connection.
		uint8[] bytes;
		for (uint i = 0; i < received.length(); i++) bytes.insert_last(character_to_ascii(received[i]));
		telnet.handle_incoming_data(bytes);
	}
	sock.close();
}
```
