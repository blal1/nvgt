# Telnet Client (telnet.nvgt)
A parser for the telnet protocol (RFC 854), which is used by text based servers such as MUDs. It separates the commands of the protocol from the text, and builds the commands to send. It doesn't connect to anything by itself.

## Important: this include doesn't compile at present
The current version of telnet.nvgt contains errors, so any script that includes it fails to compile. The pages of this section describe what it is meant to do. Until it is repaired, use code such as the example below, which handles the parts of telnet that most text games need and doesn't use the include.

The errors are the word `publicc` in front of the methods from send_nop() to send_ga(), an enum declared inside of a class, `public` and `private` in places where they aren't accepted, a `shared` class that uses types that aren't shared, and `length` used without parentheses. Once those are fixed, these problems remain:
* The option of a negotiation is read from the wrong variable, and reading it fails if it hasn't arrived yet.
* A subnegotiation that arrives in several parts loses all but the last of them.
* After an escaped 255 within a subnegotiation, the next byte is misread if it is 240.
* The bytes passed to send_subnegotiation_data() aren't escaped.

## Location
The file is `extra/includes/telnet.nvgt` in the NVGT repository. It isn't one of the standard includes in `release/include`, so copy it to the folder of your project to use it.

## How telnet works
Telnet runs over a TCP connection, for which NVGT has the stream_socket class. The network class can't be used, as it only talks to other programs that use ENet.

Most of what is sent is plain text. The byte 255, called IAC for "interpret as command", announces that something else follows:
* A command is a single byte, such as 241 for "no operation" or 249 for "go ahead".
* A negotiation is one of WILL, WONT, DO and DONT, followed by the number of an option. WILL and WONT are about what the sender does itself, DO and DONT are about what it wants the other end to do.
* A subnegotiation carries more details about an option. It begins with SB and ends with IAC SE.
* Two bytes of 255 in a row stand for a single 255 in the text.

These rules keep both ends from answering each other forever:
* Answer WILL with DO if you want the option, or else with DONT.
* Answer DO with WILL if you support the option, or else with WONT.
* If an option that is on is turned off with WONT or DONT, confirm it with DONT or WONT. This can't be refused.
* Don't answer a request for something that is already the case.

Telnet isn't encrypted. Anybody on the way can read the text, including a password that is typed in.

## Example
```NVGT
// A small telnet client that refuses every option. It doesn't use the include.
const uint8 IAC = 255, DONT = 254, DO = 253, WONT = 252, WILL = 251, SB = 250, SE = 240;

class telnet_parser {
	string reply; // What must be sent back to the server.
	private int state = 0; // 0 text, 1 after IAC, 2 option expected, 3 subnegotiation, 4 IAC within a subnegotiation.
	private uint8 request = 0;

	// Returns the text in the data. The state is kept, as a sequence can be split between two calls.
	string parse(const string&in data) {
		string text;
		for (uint i = 0; i < data.length(); i++) {
			uint8 b = character_to_ascii(data[i]);
			if (state == 0) {
				if (b == IAC) state = 1;
				else text += data[i];
			} else if (state == 1) {
				state = 0;
				if (b == IAC) text += data[i];
				else if (b == SB) state = 3;
				else if (b >= WILL && b <= DONT) {
					request = b;
					state = 2;
				}
				// Other commands are ignored.
			} else if (state == 2) {
				state = 0;
				// Everything is off and stays off, so WONT and DONT need no answer.
				if (request == DO) add_reply(WONT, b);
				else if (request == WILL) add_reply(DONT, b);
			} else if (state == 3) {
				if (b == IAC) state = 4;
			} else state = b == SE ? 0 : 3;
		}
		return text;
	}

	private void add_reply(uint8 command, uint8 option) {
		reply += ascii_to_character(IAC) + ascii_to_character(command) + ascii_to_character(option);
	}
}

void main() {
	string host = input_box("Telnet", "Host name");
	if (host.empty()) return;
	string port = input_box("Telnet", "Port", "23");
	show_window("Telnet");
	try {
		stream_socket sock;
		sock.connect(socket_address(host, parse_int(port)), timespan(10, 0)); // Give up after 10 seconds.
		telnet_parser parser;
		bool open = true;
		while (open && !key_pressed(KEY_ESCAPE)) {
			wait(5);
			timespan no_wait(0);
			while (open && sock.poll(no_wait, SOCKET_SELECT_READ)) {
				string data = sock.receive_bytes(4096, 0);
				if (data.empty()) open = false; // The server has closed the connection.
				string text = parser.parse(data);
				if (!parser.reply.empty()) {
					sock.send_bytes(parser.reply);
					parser.reply = "";
				}
				if (!text.empty()) screen_reader_speak(text, false);
			}
			if (open && key_pressed(KEY_RETURN)) {
				string line = input_box("Telnet", "What do you want to send?");
				sock.send_bytes(line + "\r\n");
			}
		}
		sock.close();
	} catch {
		alert("Error", get_exception_info());
	}
}
```
