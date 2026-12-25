# Networking and Multiplayer Tutorial
This tutorial builds a small multiplayer game: players join a server under a name, walk around the same map, hear about each other's arrival and chat. It starts with two programs that only exchange a greeting, then designs a protocol, and then puts a complete server and client together. The last parts deal with passwords, web requests and testing.

You should know how to write a game loop and a class. No knowledge of networks is needed.

## How network games work

### Clients and a server
In most network games, one program called the server holds the real state of the game. Each player runs another program, the client, which connects to the server. Clients don't talk to each other. A client tells the server what its player wants to do, the server decides what happens, and then tells every client about it.

This has a big advantage: there is only one truth. If two players grab the same item at the same moment, the server decides who gets it.

### Addresses and ports
A client finds a server by its address, such as `example.com` or `203.0.113.5`, and a port, a number from 1 to 65535 that tells apart the programs on one computer. The address `127.0.0.1` always means the computer that the program is running on, so both programs of this tutorial can be tested on one machine.

If your server runs at home, players on the internet can usually only reach it once you forward its port in your router, and allow it in the firewall. The port must be opened for UDP, not for TCP.

### Two kinds of delivery
Data travels over the internet in packets, and any packet can get lost, or be overtaken by a later one. There are two traditional ways of dealing with this:
* TCP, which most web pages use, repeats lost data and delivers everything in order. Nothing is missing, but when a packet is lost everything behind it has to wait.
* UDP delivers whatever arrives. Nothing ever waits, but some of it may be missing.

A game needs both. A chat message must arrive. But if the position of a player gets lost, repeating it is pointless, because a newer position is already on its way.

NVGT's `network` class uses a library called ENet, which works over UDP and lets you choose for each message:
* A reliable message is repeated until it arrives, and reliable messages on one channel stay in order.
* An unreliable message is sent once. It may get lost, but an old one is never delivered after a newer one on the same channel.

In both cases you receive whole messages: what one end passes to a single call of send(), the other end receives in a single event.

### Channels
Each connection has several channels, numbered from 0. Messages only wait for lost messages on their own channel. If chat is on one channel and important game events are on another, a lost chat line doesn't hold up the game.

There is a consequence that is easy to forget: there is no order between channels. If the server sends "Sam has joined" on channel 0 and Sam's position on channel 1, the position may arrive first. The client must be able to deal with a position of somebody it hasn't heard of.

### Peers and events
Whoever is at the other end of a connection is called a peer, and has a number, the peer ID. Everything that happens is delivered as an event by the request() method:
* event_connect: a connection has been made.
* event_receive: a message has arrived.
* event_disconnect: a connection has ended.
* event_disconnect_timeout: the peer has stopped answering. This is only used if you set receive_timeout_event to true. Otherwise you get event_disconnect here too.
* event_none: nothing has happened.

## A first server
This server greets everybody who connects, and sends every message back to its sender.

```NVGT
#pragma console
void main() {
	show_window("Echo server");
	network server;
	if (!server.setup_server(12345, 2, 32)) { // Port 12345, 2 channels, up to 32 clients.
		alert("Error", "The server could not be started. Is another copy of it running?");
		return;
	}
	println("The server is running. Press escape in its window to stop it.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		const network_event@ e = server.request();
		while (e.type != event_none) {
			if (e.type == event_connect) {
				println("Peer " + e.peer_id + " has connected from " + server.get_peer_address(e.peer_id));
				server.send_reliable(e.peer_id, "Welcome!", 0);
			} else if (e.type == event_receive) {
				println("Peer " + e.peer_id + " says: " + e.message);
				server.send_reliable(e.peer_id, "You said: " + e.message, 0);
			} else if (e.type == event_disconnect) println("Peer " + e.peer_id + " has left");
			@e = server.request();
		}
	}
	server.destroy();
}
```

Two things here matter in every network program.

First, the event is declared as `const network_event@`. Without the const the script doesn't compile, because request() returns a handle that you may read but not change.

Second, the inner loop keeps calling request() until it returns event_none. If you handled only one event per turn of the game loop, a busy server would receive messages faster than it handles them, and the delay would grow without end.

## A first client
```NVGT
void main() {
	show_window("Echo client");
	network client;
	client.setup_client(2, 1); // 2 channels like the server, and a single connection.
	uint64 server_id = client.connect("127.0.0.1", 12345);
	if (server_id == 0) {
		alert("Error", "Could not start connecting.");
		return;
	}
	bool connected = false;
	timer waiting;
	while (true) {
		wait(5);
		const network_event@ e = client.request();
		while (e.type != event_none) {
			if (e.type == event_connect) connected = true;
			else if (e.type == event_receive) screen_reader_speak(e.message, false);
			else if (e.type == event_disconnect) {
				alert("Echo client", connected ? "The connection was closed." : "The server doesn't answer.");
				return;
			}
			@e = client.request();
		}
		if (!connected && waiting.elapsed > 8000) {
			alert("Echo client", "The server doesn't answer.");
			return;
		}
		if (connected && key_pressed(KEY_SPACE)) client.send_reliable(server_id, "Hello from the client", 0);
		if (key_pressed(KEY_ESCAPE)) break;
	}
	client.destroy();
}
```

Start the server, then the client, and press space.

Note that connect() returns at once. The peer ID that it returns only says that the attempt has begun. The connection is ready when event_connect arrives, and anything sent before that fails. Left alone, ENet may try for about 30 seconds, so the client sets its own limit of 8 seconds.

## Designing a protocol
A network message is just a string. The protocol is the agreement about what those strings mean, and it is worth writing down before writing any code.

The messages of our game consist of fields separated by tab characters, and the first field says what kind of message it is. A tab is a good separator because nobody needs one in a name or a chat message.

From the client to the server:
* `HELLO`, version, name: asks to join the game. This must be the first message.
* `DIR`, x, y: the direction in which the player wants to walk. Each is -1, 0 or 1, and 0, 0 means standing still.
* `CHAT`, text: says something to everybody.

From the server to a client:
* `REFUSED`, reason: the player may not join, or is being thrown out. The connection closes after this.
* `WELCOME`, id, width, height: the player has joined. Gives their own ID and the size of the map.
* `PLAYER`, id, name: somebody who was already in the game when this client joined.
* `JOIN`, id, name: somebody has just joined.
* `LEAVE`, id: somebody has left.
* `POS`, then id, x, y for each player: where everybody is.
* `CHAT`, name, text: somebody has said something.

The channels:
* Channel 0 carries everything that must arrive, always reliably.
* Channel 1 carries the positions, unreliably, 10 times a second.
* Channel 2 carries the chat, reliably.

Some decisions in this protocol deserve an explanation.

The version comes first. One day you will change the protocol, and somebody will still have the old client. With a version number the server can tell them to update, rather than letting the game behave strangely.

The client sends a direction, not a position. This is the most important decision of all. If the client could say "I am at 10, 5", then a modified client could say so as well, and a cheater would be anywhere at any time. Here the client only says what the player wants, and the server does the walking at the speed that it allows.

A position message contains everybody's complete position, rather than "one step to the right". Such a message makes sense on its own, so it doesn't matter if the previous one was lost.

## Never trust the client
Anybody can write a program that connects to your server and sends it whatever they like. It doesn't help that your own client would never send a name with 5000 characters. So the server checks everything that arrives:
* The length of the message, before doing anything with it.
* The number of messages per second, so that nobody can keep the server busy or flood the chat.
* Whether the message is allowed at this moment. Somebody who hasn't joined can't chat.
* The number of fields, because reading a field that doesn't exist throws an exception, which ends the server for everybody.
* Each value. Is the direction really -1, 0 or 1? Does the name contain only characters that are allowed?

The same goes for calculations. Damage, prices, scores and what is in a chest belong on the server. The client can be told about them, but is never asked.

## The server
This is the complete server. The explanations follow after it.

```NVGT
#pragma console
const uint16 PORT = 12345;
const string PROTOCOL_VERSION = "1";
const uint8 CHANNEL_GAME = 0;
const uint8 CHANNEL_POSITIONS = 1;
const uint8 CHANNEL_CHAT = 2;
const uint8 CHANNEL_COUNT = 3;
const uint MAX_PLAYERS = 50;
const int MAP_WIDTH = 30;
const int MAP_HEIGHT = 30;
const int STEP_TIME = 200; // Milliseconds per step, so 5 steps per second.
const int POSITION_INTERVAL = 100;
const int HELLO_TIME = 5000; // How long a new connection has to introduce itself.
const uint MAX_MESSAGE_LENGTH = 500;
const uint MAX_CHAT_LENGTH = 200;
const uint MAX_MESSAGES_PER_SECOND = 30;

class player {
	uint64 id;
	string name;
	bool joined = false; // False until a valid HELLO has arrived.
	int x = 0, y = 0;
	int dx = 0, dy = 0; // The direction the player wants to walk in.
	timer connected_time, step_timer, rate_timer;
	uint message_count = 0;
	player(uint64 id) {
		this.id = id;
	}
}

network server;
player@[] players; // Everybody who is connected, whether or not they have joined.

void main() {
	show_window("Game server");
	server.receive_timeout_event = true;
	if (!server.setup_server(PORT, CHANNEL_COUNT, MAX_PLAYERS + 10)) {
		alert("Error", "Port " + PORT + " could not be opened. Is another copy of the server running?");
		return;
	}
	server.duplicate_peers = 5; // One address can't take all the places.
	println("The server is running. Press escape in its window to stop it.");
	timer position_timer;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		handle_events();
		remove_silent_peers();
		move_players();
		if (position_timer.elapsed >= POSITION_INTERVAL) {
			position_timer.restart();
			send_positions();
		}
	}
	shut_down();
}

// Events.

void handle_events() {
	const network_event@ e = server.request();
	while (e.type != event_none) {
		if (e.type == event_connect) on_connect(e.peer_id);
		else if (e.type == event_receive) on_message(e.peer_id, e.message);
		else if (e.type == event_disconnect) remove_player(e.peer_id, "has left");
		else if (e.type == event_disconnect_timeout) remove_player(e.peer_id, "has lost the connection");
		@e = server.request();
	}
}

void on_connect(uint64 id) {
	println("Peer " + id + " has connected from " + server.get_peer_address(id));
	if (players.length() >= MAX_PLAYERS) {
		refuse(id, "The server is full.");
		return;
	}
	players.insert_last(player(id));
}

void on_message(uint64 id, const string&in message) {
	player@ p = find_player(id);
	if (p is null) return; // Somebody who has already been thrown out.
	if (message.length() > MAX_MESSAGE_LENGTH) {
		refuse(id, "Your message was too long.");
		return;
	}
	if (p.rate_timer.elapsed >= 1000) {
		p.rate_timer.restart();
		p.message_count = 0;
	}
	p.message_count++;
	if (p.message_count > MAX_MESSAGES_PER_SECOND) {
		refuse(id, "You sent too many messages.");
		return;
	}
	string[]@ fields = message.split("\t", true, true); // The last argument keeps empty fields in the middle.
	if (fields.length() == 0) return;
	if (!p.joined) {
		if (fields[0] == "HELLO") on_hello(p, fields);
		else refuse(id, "Unexpected message.");
		return;
	}
	if (fields[0] == "DIR") on_direction(p, fields);
	else if (fields[0] == "CHAT") on_chat(p, fields);
	// Anything else is ignored.
}

void on_hello(player@ p, string[]@ fields) {
	if (fields.length() < 2 || fields[1] != PROTOCOL_VERSION) {
		refuse(p.id, "This server needs another version of the game. Please update.");
		return;
	}
	if (fields.length() != 3 || !is_valid_name(fields[2])) {
		refuse(p.id, "A name must have 2 to 20 characters, and only contain unaccented letters, digits and single spaces.");
		return;
	}
	if (name_in_use(fields[2])) {
		refuse(p.id, "Somebody with that name is already playing.");
		return;
	}
	p.name = fields[2];
	p.x = random(0, MAP_WIDTH - 1);
	p.y = random(0, MAP_HEIGHT - 1);
	server.send_reliable(p.id, "WELCOME\t" + p.id + "\t" + MAP_WIDTH + "\t" + MAP_HEIGHT, CHANNEL_GAME);
	// The newcomer hears about everybody else first, then everybody hears about the newcomer.
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined) server.send_reliable(p.id, "PLAYER\t" + players[i].id + "\t" + players[i].name, CHANNEL_GAME);
	}
	p.joined = true;
	send_to_joined("JOIN\t" + p.id + "\t" + p.name, CHANNEL_GAME, true);
	println(p.name + " has joined as peer " + p.id);
}

void on_direction(player@ p, string[]@ fields) {
	if (fields.length() != 3 || !is_direction(fields[1]) || !is_direction(fields[2])) return;
	p.dx = parse_int(fields[1]);
	p.dy = parse_int(fields[2]);
}

void on_chat(player@ p, string[]@ fields) {
	if (fields.length() != 2) return;
	string text = clean_text(fields[1]);
	if (text.empty() || text.length() > MAX_CHAT_LENGTH) return;
	println(p.name + ": " + text);
	send_to_joined("CHAT\t" + p.name + "\t" + text, CHANNEL_CHAT, true);
}

// The game.

void move_players() {
	for (uint i = 0; i < players.length(); i++) {
		player@ p = players[i];
		if (!p.joined || (p.dx == 0 && p.dy == 0) || p.step_timer.elapsed < STEP_TIME) continue;
		p.step_timer.restart();
		int x = p.x + p.dx, y = p.y + p.dy;
		if (x >= 0 && x < MAP_WIDTH) p.x = x;
		if (y >= 0 && y < MAP_HEIGHT) p.y = y;
	}
}

void send_positions() {
	string message = "POS";
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined) message += "\t" + players[i].id + "\t" + players[i].x + "\t" + players[i].y;
	}
	send_to_joined(message, CHANNEL_POSITIONS, false);
}

// Managing players.

player@ find_player(uint64 id) {
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].id == id) return players[i];
	}
	return null;
}

void send_to_joined(const string&in message, uint8 channel, bool reliable) {
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined) server.send(players[i].id, message, channel, reliable);
	}
}

void remove_player(uint64 id, const string&in reason) {
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].id != id) continue;
		player@ p = players[i];
		players.remove_at(i);
		if (p.joined) {
			println(p.name + " " + reason);
			send_to_joined("LEAVE\t" + p.id, CHANNEL_GAME, true);
		}
		return;
	}
}

// Tells a peer why it can't stay, and disconnects it once that message has been sent.
void refuse(uint64 id, const string&in reason) {
	println("Peer " + id + " was refused: " + reason);
	server.send_reliable(id, "REFUSED\t" + reason, CHANNEL_GAME);
	server.disconnect_peer_softly(id);
	remove_player(id, "was thrown out");
}

void remove_silent_peers() {
	// Backwards, because refuse() removes the player from the list.
	for (int i = int(players.length()) - 1; i >= 0; i--) {
		if (!players[i].joined && players[i].connected_time.elapsed > HELLO_TIME) refuse(players[i].id, "You didn't introduce yourself.");
	}
}

void shut_down() {
	println("Shutting down");
	while (players.length() > 0) refuse(players[0].id, "The server is shutting down.");
	timer waiting;
	while (server.connected_peers > 0 && waiting.elapsed < 2000) server.request(10);
	server.destroy();
}

// Checking what clients send.

bool is_direction(const string&in value) {
	return value == "-1" || value == "0" || value == "1";
}

bool is_valid_name(const string&in name) {
	const string allowed = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";
	if (name.length() < 2 || name.length() > 20) return false;
	if (name[0] == " " || name[name.length() - 1] == " " || name.find_first("  ") >= 0) return false;
	for (uint i = 0; i < name.length(); i++) {
		if (allowed.find_first(name[i]) < 0) return false;
	}
	return true;
}

bool name_in_use(const string&in name) {
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined && players[i].name.lower() == name.lower()) return true;
	}
	return false;
}

// Removes line breaks and other control characters, all of which come before the space.
string clean_text(const string&in text) {
	string result;
	for (uint i = 0; i < text.length(); i++) {
		if (text[i] >= " ") result += text[i];
	}
	return result.trim_whitespace();
}
```

### What to notice
Connecting isn't the same as joining. A peer is put on the list when it connects, but takes part only once a valid HELLO has arrived. A peer that stays silent for 5 seconds is disconnected, as otherwise somebody could occupy every place without playing. For the same reason positions and chat go to the players that have joined, not to peer ID 0, which would include everybody who is merely connected.

setup_server() is given 10 more places than there are players. When the game is full, the next client still gets a connection, and is told that the server is full. Without the extra places it would get no answer at all.

refuse() sends the reason and then calls disconnect_peer_softly(), which waits until the message has been sent. disconnect_peer() could throw it away. After refuse() a few messages of that peer may still arrive, which is why on_message() does nothing if it can't find the player.

The server measures the time between steps itself. A client that changes direction many times a second doesn't walk any faster, because the server takes a step only when step_timer says that enough time has passed.

Each peer may send 30 messages per second. A normal client only sends something when the player presses or releases a key, so this is plenty.

If you want to run a server on a machine without a screen, such as a rented Linux server, leave out show_window() and use another way to stop the program, for example by checking now and then whether a certain file exists.

## The client
```NVGT
const uint16 PORT = 12345;
const string PROTOCOL_VERSION = "1";
const uint8 CHANNEL_GAME = 0;
const uint8 CHANNEL_POSITIONS = 1;
const uint8 CHANNEL_CHAT = 2;
const uint8 CHANNEL_COUNT = 3;

class player {
	string id; // The client never calculates with IDs, so they can stay text.
	string name;
	int x = -1, y = -1; // -1 until the first position arrives.
	player(const string&in id, const string&in name) {
		this.id = id;
		this.name = name;
	}
}

network net;
uint64 server_id;
player@[] players;
string my_id;
bool connected = false;
bool joined = false;
string closing_reason = "The connection to the server was lost.";
int sent_dx = 0, sent_dy = 0; // The direction that the server knows about.

void main() {
	string host = input_box("Join a game", "Address of the server", "127.0.0.1");
	if (host.empty()) return;
	string name = input_box("Join a game", "Your name");
	if (name.empty()) return;
	show_window("Multiplayer example");
	if (!connect(host)) {
		net.destroy();
		alert("Error", "The server doesn't answer.");
		return;
	}
	net.send_reliable(server_id, "HELLO\t" + PROTOCOL_VERSION + "\t" + name, CHANNEL_GAME);
	while (connected) {
		wait(5);
		handle_events();
		if (joined) handle_keys();
		if (key_pressed(KEY_ESCAPE)) {
			leave();
			return;
		}
	}
	net.destroy();
	alert("Disconnected", closing_reason);
}

bool connect(const string&in host) {
	if (!net.setup_client(CHANNEL_COUNT, 1)) return false;
	server_id = net.connect(host, PORT);
	if (server_id == 0) return false;
	screen_reader_speak("Connecting");
	timer waiting;
	while (waiting.elapsed < 8000) {
		wait(5);
		const network_event@ e = net.request();
		if (e.type == event_connect) {
			connected = true;
			return true;
		}
		if (e.type == event_disconnect) return false;
	}
	return false;
}

// Says goodbye properly, so that the others hear at once that this player has left.
void leave() {
	net.disconnect_peer_softly(server_id);
	timer waiting;
	while (waiting.elapsed < 1000) {
		if (net.request(10).type == event_disconnect) break;
	}
	net.destroy();
}

void handle_events() {
	const network_event@ e = net.request();
	while (e.type != event_none) {
		if (e.type == event_receive) on_message(e.message);
		else if (e.type == event_disconnect) connected = false;
		@e = net.request();
	}
}

void on_message(const string&in message) {
	string[]@ fields = message.split("\t", true, true);
	uint count = fields.length();
	if (count == 0) return;
	string type = fields[0];
	if (type == "REFUSED" && count == 2) closing_reason = fields[1];
	else if (type == "WELCOME" && count == 4) {
		my_id = fields[1];
		joined = true;
		screen_reader_speak("Welcome. The map is " + fields[2] + " by " + fields[3] + " steps.", false);
	} else if (type == "PLAYER" && count == 3) players.insert_last(player(fields[1], fields[2]));
	else if (type == "JOIN" && count == 3) {
		players.insert_last(player(fields[1], fields[2]));
		if (fields[1] != my_id) screen_reader_speak(fields[2] + " has joined", false);
	} else if (type == "LEAVE" && count == 2) {
		for (uint i = 0; i < players.length(); i++) {
			if (players[i].id != fields[1]) continue;
			screen_reader_speak(players[i].name + " has left", false);
			players.remove_at(i);
			break;
		}
	} else if (type == "CHAT" && count == 3) screen_reader_speak(fields[1] + " says: " + fields[2], false);
	else if (type == "POS") {
		for (uint i = 1; i + 2 < count; i += 3) set_position(fields[i], parse_int(fields[i + 1]), parse_int(fields[i + 2]));
	}
}

player@ find_player(const string&in id) {
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].id == id) return players[i];
	}
	return null;
}

void set_position(const string&in id, int x, int y) {
	player@ p = find_player(id);
	if (p is null) return; // This position arrived before the news that somebody has joined, or after they left.
	if (p.x == x && p.y == y) return;
	p.x = x;
	p.y = y;
	// A real game would play a footstep here, at the position of this player.
	if (id == my_id) screen_reader_speak(x + ", " + y);
}

void handle_keys() {
	int dx = 0, dy = 0;
	if (key_down(KEY_LEFT)) dx--;
	if (key_down(KEY_RIGHT)) dx++;
	if (key_down(KEY_DOWN)) dy--;
	if (key_down(KEY_UP)) dy++;
	send_direction(dx, dy);
	if (key_pressed(KEY_C)) {
		player@ me = find_player(my_id);
		if (me !is null) screen_reader_speak(me.x + ", " + me.y);
	}
	if (key_pressed(KEY_P)) {
		string text = "Players: " + players.length();
		for (uint i = 0; i < players.length(); i++) text += ". " + players[i].name + " at " + players[i].x + ", " + players[i].y;
		screen_reader_speak(text);
	}
	if (key_pressed(KEY_RETURN)) {
		send_direction(0, 0); // Stand still while typing.
		string text = input_box("Chat", "What do you want to say?");
		if (!text.empty()) net.send_reliable(server_id, "CHAT\t" + text.replace("\t", " "), CHANNEL_CHAT);
	}
}

// Only sends something if the direction has changed.
void send_direction(int dx, int dy) {
	if (dx == sent_dx && dy == sent_dy) return;
	sent_dx = dx;
	sent_dy = dy;
	net.send_reliable(server_id, "DIR\t" + dx + "\t" + dy, CHANNEL_GAME);
}
```

Walk with the arrow keys, press C for your coordinates, P for a list of players, enter to chat, and escape to leave. Start the server and two clients to see players meet.

### What to notice
The direction is sent reliably, and only when it changes. If the message that a key was released got lost, the player would walk on forever.

The client doesn't move its own player. It waits until the server reports the new position. This keeps the code simple and makes sure that every client agrees, but a step is only heard after a round trip to the server. On a slow connection the player notices that delay. See further on for how to hide it.

input_box() stops the script until the player has finished typing, so request() isn't called for a while. The connection survives that: after keep_alive_time milliseconds, one second by default, NVGT answers the server in the background and stores what arrives until the next call to request(). Everything that others said in the meantime is then spoken when the box closes. A real game would let the player type within its own game loop.

The number of fields is checked here too. A client can trust its server far more than the other way round, but a mistake in the server shouldn't crash every client.

## Lost connections
A player can leave in two ways. If the client disconnects, the server gets event_disconnect at once. If the client crashes, or its internet connection breaks down, nobody tells the server. ENet notices because its messages are no longer confirmed, and gives up after 10 to 35 seconds. Our server uses receive_timeout_event to tell the two cases apart in its log.

You don't need to send messages of your own to keep a quiet connection open. ENet does that by itself.

To show a player how good their connection is, use get_peer_average_round_trip_time(). It gives the average time in milliseconds that a message needs to get there and be confirmed.

## Improving the game
Once this works, here are the usual next steps:
* Hiding the delay: the client moves its own player at once, and corrects the position when the server reports another. This is called client side prediction. The server's position remains the one that counts.
* Smooth movement of others: positions arrive 10 times a second and not quite regularly. Play the footsteps of other players from a position that moves gradually towards the last one reported.
* Sending less: with many players, send each of them only the positions of those near enough to be heard, and only when somebody has moved. If you do the latter, repeat all positions about once a second, as the last unreliable message before somebody stops may be the one that gets lost.
* Keeping messages small: an unreliable message of more than about 1300 bytes no longer fits in one packet and is sent reliably. With this protocol that happens at somewhat more than 100 players.
* Combining small messages: if the server sends many messages per turn of its loop, set send_immediately to false, so that they can share packets.
* Saving: write the data of a player to disk when they leave, and every few minutes, so that a crash of the server costs little.

The network_sync.nvgt include can do several of these for you. It sends only what has changed to those who may know it, repeats the last position reliably, plays the movement of others smoothly, and calls functions on the other end by name. It is worth a look before you extend the protocol by yourself, though knowing how one works helps to use it.

If traffic is a concern, measure it before changing anything. The bytes_sent and bytes_received properties show how much there really is.

## Accounts and passwords
Our game lets anybody use any name that is free. As soon as players have accounts there is a password, and that needs care.

Messages of the network class aren't encrypted. Anybody who can listen in between, for example on the same public wireless network, can read them. So never send a password with send(). Hashing the password in the client first doesn't help, because then whoever listens can simply send the same hash.

Use HTTPS for the login instead, which encrypts the connection and proves that the server is the right one:
* The client sends the name and password to your web server with HTTPS.
* The web server checks them and returns a token, a long random text that is valid once and only for a minute or so.
* The client connects to the game server and sends the token in its HELLO message, instead of a name.
* The game server asks the web server to whom the token belongs, and from then on knows which account the peer has.

Somebody who listens in can still see the token, but it is worthless once it has been used, and it doesn't reveal the password. What is said in the game itself stays readable, so ask players not to share secrets in the chat.

Here is the client's part. The address is an example, and the web service behind it is up to you.

```NVGT
// Returns a token for the game server, or an empty string with the reason in error.
string log_in(const string&in name, const string&in password, string&out error) {
	http h;
	h.max_retries = 1; // Don't repeat the login automatically, and don't follow redirects.
	h.post("https://example.com/game/login", "name=" + url_encode(name, "&=+#") + "&password=" + url_encode(password, "&=+#"));
	while (!h.complete) wait(5);
	string answer = h.response_body;
	if (h.status_code == 200) return answer.trim_whitespace();
	if (h.status_code == 0) error = "The login server can't be reached.";
	else if (h.status_code == 401) error = "The name or password is wrong.";
	else error = "The login server answered with status " + h.status_code + ".";
	return "";
}
void main() {
	string name = input_box("Log in", "Name");
	string password = input_box("Log in", "Password");
	if (name.empty() || password.empty()) return;
	show_window("Logging in");
	string error;
	string token = log_in(name, password, error);
	if (token.empty()) alert("Error", error);
	else alert("Logged in", "The game would now connect and send the token.");
}
```

input_box() shows the password on the screen while it is typed. In a real game use a password field of an audio form instead.

NVGT checks the certificate of the server for you on Windows, Linux and macOS. On Android and iOS that check is off by default, see ssl_verify_certificates, so a login there isn't protected against somebody who pretends to be your server. Never turn ssl_verify_certificates off in a game that you release, because then anybody in between can do so everywhere and collect the passwords.

On the server, never store the passwords themselves. Store the result of password_hash, which is designed for passwords, and check them with password_verify. The string_hash functions are meant for other purposes and are far too fast: somebody who steals the file could try enormous numbers of passwords. Also limit the number of attempts per account and per address.

And don't put any secret into the client, such as the password of a database. Whatever is in your game can be extracted from it.

## Web requests
Many games never need a server of their own, but only a web request now and then, for example to check for a new version. For that use the http class, which works in the background:

```NVGT
void main() {
	show_window("Version check");
	http h;
	h.get("https://nvgt.dev/downloads/latest_version");
	while (!h.complete) {
		wait(5); // The game could go on here.
		if (key_pressed(KEY_ESCAPE)) return; // Destroying the object cancels the request.
	}
	if (h.status_code == 200) alert("Latest version of NVGT", h.response_body);
	else if (h.status_code == 0) alert("Error", "The server could not be reached.");
	else alert("Error", "The server answered with " + h.status_code + " " + http_status_reason(http_status(h.status_code)));
}
```

If the script may wait for the answer, url_get() does the same in one line. Always check the status. An error page is a response body too, and shouldn't be mistaken for the version number or saved as the file you asked for.

For a permanent connection to a web service use web_socket, and for other protocols that work over TCP use stream_socket. The network class can't talk to either, because it only understands ENet.

## Testing
* Start the server and several clients on one computer first, with the address 127.0.0.1.
* Then test over the internet, with somebody else or with a rented server. A longer delay shows problems that never appear on your own computer.
* Simulate a bad connection. Programs such as clumsy for Windows, or netem on Linux, can delay and drop packets on purpose.
* End a client with the task manager, and check that the server removes the player after a while.
* Write a client that misbehaves. Have it send empty messages, messages without fields, very long ones, thousands of them, and random bytes. The server must survive all of that.

If a client can't connect, check these things in order: is the server running, is the address right, do both use the same port, does the firewall of the server allow that port for UDP, and is it forwarded in the router? If both ends connect but don't understand each other, check that they use the same number of channels, the same packet_compression setting and the same version of your protocol.

## Where to go from here
The reference of the network class describes every method and property used here. The Networking Cookbook has short programs for single tasks, such as downloads, tables of scores, web sockets and rate limits. The project The Harbor builds a complete online world with accounts, saved players and moderation, and shows how to run it for months. For audio, see the tutorial on audio and 3D spatialization, which explains how to place the sound of another player. For saving players, see the tutorial on serialization.
