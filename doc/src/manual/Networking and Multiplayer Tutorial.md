# Networking and Multiplayer Tutorial

## Introduction

NVGT provides comprehensive networking capabilities for creating multiplayer games and internet-connected applications. The networking system includes:

* **ENet UDP networking**: Fast, reliable UDP-based multiplayer networking with channels, reliability layers, and connection management.
* **HTTP/HTTPS requests**: Fetch data from web APIs, download files, and communicate with web services.
* **WebSockets**: Real-time bidirectional communication with web servers.
* **FTP client**: File transfer protocol support for uploading and downloading files.

This tutorial focuses primarily on the ENet networking system for multiplayer games, as well as HTTP requests for web integration.

## ENet Multiplayer Networking

ENet is a reliable UDP networking library that provides the best of both worlds: the speed of UDP with optional reliability guarantees similar to TCP. It's designed specifically for real-time games.

### Key Concepts

* **Host**: An ENet host can be either a server (accepting connections) or a client (connecting to servers).
* **Peer**: A connected remote endpoint. The server sees each client as a peer; each client sees the server as a peer.
* **Channel**: Separate streams within a connection. Messages on different channels don't block each other.
* **Reliable vs Unreliable**: Messages can be sent reliably (guaranteed delivery, in-order) or unreliably (faster, may be lost).

### Creating a Server

```nvgt
void main() {
	show_window("Server");
	
	network server;
	
	// Set up the server on port 7777 with 2 channels and max 32 peers
	if (!server.setup_server(7777, 2, 32)) {
		alert("Error", "Failed to start server");
		return;
	}
	
	println("Server started on port 7777");
	
	while (true) {
		wait(5);
		
		// Check for network events (timeout 0 = non-blocking)
		const network_event@ event = server.request(0);
		
		if (event.type == event_connect) {
			println("Client connected! Peer ID: " + event.peer_id);
			server.send(event.peer_id, "Welcome to the server!", 0, true);
		}
		else if (event.type == event_disconnect) {
			println("Client disconnected: " + event.peer_id);
		}
		else if (event.type == event_receive) {
			println("Received from " + event.peer_id + ": " + event.message);
			
			// Echo the message back
			server.send(event.peer_id, "You said: " + event.message, 0, true);
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
	
	server.destroy();
}
```

### Creating a Client

```nvgt
void main() {
	show_window("Client");
	
	network client;
	
	// Set up as a client with 2 channels, can connect to 1 server
	if (!client.setup_client(2, 1)) {
		alert("Error", "Failed to initialize client");
		return;
	}
	
	// Connect to the server
	uint64 server_id = client.connect("localhost", 7777);
	if (server_id == 0) {
		alert("Error", "Failed to connect");
		return;
	}
	
	println("Connecting to server...");
	
	bool connected = false;
	while (true) {
		wait(5);
		
		const network_event@ event = client.request(0);
		
		if (event.type == event_connect) {
			println("Connected to server!");
			connected = true;
		}
		else if (event.type == event_disconnect) {
			println("Disconnected from server");
			connected = false;
		}
		else if (event.type == event_receive) {
			println("Server says: " + event.message);
		}
		
		// Send a message when pressing space
		if (connected and key_pressed(KEY_SPACE)) {
			client.send(server_id, "Hello from client!", 0, true);
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
	
	client.destroy();
}
```

## Network Event Types

The `network_event` class contains information about network activity:

| Property | Type | Description |
|----------|------|-------------|
| `type` | int | The event type (see below) |
| `peer_id` | uint64 | The peer associated with this event |
| `channel` | uint | The channel the message was received on |
| `message` | string | The message data (for receive events) |

### Event Types

* `event_none`: No event occurred
* `event_connect`: A new peer connected
* `event_disconnect`: A peer disconnected normally
* `event_disconnect_timeout`: A peer disconnected due to timeout
* `event_receive`: Data was received from a peer

## Channels and Reliability

### Using Channels

Channels allow you to separate different types of messages. Messages on different channels don't block each other, which is useful for separating time-critical data from less urgent data:

```nvgt
// Channel 0: Game state updates (high priority)
// Channel 1: Chat messages (lower priority)

// Send critical game data on channel 0
server.send(peer_id, game_state_data, 0, true);

// Send chat on channel 1
server.send(peer_id, "Player says: Hello!", 1, true);
```

### Reliable vs Unreliable

```nvgt
// Reliable: Guaranteed delivery, in-order
// Good for: Chat, inventory changes, game events
server.send(peer_id, important_message, 0, true);  // reliable = true

// Unreliable: Faster, may be lost or reordered
// Good for: Position updates, frequently changing data
server.send(peer_id, position_update, 0, false);  // reliable = false

// Convenience methods
server.send_reliable(peer_id, message, channel);
server.send_unreliable(peer_id, message, channel);
```

### Broadcasting

Send a message to all connected peers:

```nvgt
// Send to everyone (peer_id 0 means broadcast)
server.send(0, "Server announcement!", 0, true);
```

## Connection Management

### Peer Information

```nvgt
// Get a list of all connected peers
uint64[]@ peers = server.get_peer_list();
println("Connected peers: " + peers.length());

// Get peer details
string address = server.get_peer_address(peer_id);
uint rtt = server.get_peer_average_round_trip_time(peer_id);
println("Peer " + peer_id + " at " + address + " (RTT: " + rtt + "ms)");
```

### Disconnecting Peers

```nvgt
// Graceful disconnect (waits for pending data)
server.disconnect_peer_softly(peer_id);

// Normal disconnect
server.disconnect_peer(peer_id);

// Immediate disconnect (may lose pending data)
server.disconnect_peer_forcefully(peer_id);
```

### Network Properties

```nvgt
network net;

// Enable IPv6 support (must be set before setup_server/setup_client)
net.IPV6enabled = true;

// Get connection count
uint64 count = net.connected_peers;

// Check if network is active
bool active = net.active;

// Traffic statistics
uint bytes_sent = net.bytes_sent;
uint bytes_received = net.bytes_received;
uint packets_sent = net.packets_sent;
uint packets_received = net.packets_received;

// Control packet sending behavior
net.send_immediately = true;  // Send packets immediately (default)
net.send_immediately = false; // Batch packets until flush() is called

// Enable packet compression
net.packet_compression = true;

// Set bandwidth limits (bytes per second)
net.set_bandwidth_limits(100000, 100000);  // 100 KB/s in each direction

// Control timeout event reporting
net.receive_timeout_event = true;  // Report event_disconnect_timeout separately
```

## Complete Multiplayer Example

Here's a complete example of a simple multiplayer game where players can move around and see each other:

### Server

```nvgt
#include "speech.nvgt"

class player_state {
	uint64 peer_id;
	float x, y;
	string name;
}

dictionary players;
network server;

void main() {
	show_window("Game Server");
	
	if (!server.setup_server(7777, 2, 32)) {
		alert("Error", "Failed to start server");
		return;
	}
	
	speak("Server started on port 7777");
	
	while (true) {
		wait(5);
		
		const network_event@ event = server.request(0);
		
		if (event.type == event_connect) {
			handle_connect(event.peer_id);
		}
		else if (event.type == event_disconnect or event.type == event_disconnect_timeout) {
			handle_disconnect(event.peer_id);
		}
		else if (event.type == event_receive) {
			handle_message(event.peer_id, event.message, event.channel);
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
	
	server.destroy();
}

void handle_connect(uint64 peer_id) {
	player_state@ p = player_state();
	p.peer_id = peer_id;
	p.x = 0;
	p.y = 0;
	p.name = "Player" + peer_id;
	players.set("" + peer_id, @p);
	
	// Send the new player their ID and existing players
	server.send(peer_id, "WELCOME|" + peer_id, 0, true);
	
	// Send existing players to the new player
	string[]@ keys = players.get_keys();
	for (uint i = 0; i < keys.length(); i++) {
		player_state@ existing;
		if (keys[i] != "" + peer_id and players.get(keys[i], @existing)) {
			server.send(peer_id, "PLAYER|" + existing.peer_id + "|" + existing.name + "|" + existing.x + "|" + existing.y, 0, true);
		}
	}
	
	// Broadcast the new player to everyone else
	broadcast_except("PLAYER|" + peer_id + "|" + p.name + "|" + p.x + "|" + p.y, peer_id);
	
	println("Player connected: " + peer_id);
}

void handle_disconnect(uint64 peer_id) {
	players.delete("" + peer_id);
	broadcast_except("LEAVE|" + peer_id, peer_id);
	println("Player disconnected: " + peer_id);
}

void handle_message(uint64 peer_id, const string&in message, uint channel) {
	string[]@ parts = message.split("|");
	if (parts.length() == 0) return;
	
	if (parts[0] == "MOVE" and parts.length() >= 3) {
		player_state@ p;
		if (players.get("" + peer_id, @p)) {
			p.x = parse_float(parts[1]);
			p.y = parse_float(parts[2]);
			// Broadcast position to all other players (unreliable for speed)
			server.send(0, "POS|" + peer_id + "|" + p.x + "|" + p.y, 0, false);
		}
	}
	else if (parts[0] == "CHAT" and parts.length() >= 2) {
		player_state@ p;
		if (players.get("" + peer_id, @p)) {
			server.send(0, "CHAT|" + p.name + "|" + parts[1], 1, true);
		}
	}
	else if (parts[0] == "NAME" and parts.length() >= 2) {
		player_state@ p;
		if (players.get("" + peer_id, @p)) {
			p.name = parts[1];
			server.send(0, "NAME|" + peer_id + "|" + p.name, 0, true);
		}
	}
}

void broadcast_except(const string&in message, uint64 exclude_peer) {
	uint64[]@ peers = server.get_peer_list();
	for (uint i = 0; i < peers.length(); i++) {
		if (peers[i] != exclude_peer) {
			server.send(peers[i], message, 0, true);
		}
	}
}
```

### Client

```nvgt
#include "speech.nvgt"

class remote_player {
	uint64 peer_id;
	float x, y;
	string name;
}

dictionary remote_players;
network client;
uint64 server_id;
uint64 my_id;
float my_x = 0, my_y = 0;
string my_name = "Player";
bool connected = false;

void main() {
	show_window("Game Client");
	
	my_name = input_box("Enter your name", "Name:", "Player");
	if (my_name.empty()) my_name = "Player";
	
	if (!client.setup_client(2, 1)) {
		alert("Error", "Failed to initialize client");
		return;
	}
	
	server_id = client.connect("localhost", 7777);
	if (server_id == 0) {
		alert("Error", "Failed to connect");
		return;
	}
	
	speak("Connecting to server...");
	
	timer move_timer;
	while (true) {
		wait(5);
		
		const network_event@ event = client.request(0);
		
		if (event.type == event_connect) {
			connected = true;
			speak("Connected!");
		}
		else if (event.type == event_disconnect) {
			connected = false;
			speak("Disconnected from server");
		}
		else if (event.type == event_receive) {
			handle_server_message(event.message, event.channel);
		}
		
		if (connected) {
			handle_input();
			
			// Send position updates periodically (not every frame)
			if (move_timer.elapsed >= 50) {
				client.send(server_id, "MOVE|" + my_x + "|" + my_y, 0, false);
				move_timer.restart();
			}
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
	
	client.destroy();
}

void handle_input() {
	float speed = 0.5;
	if (key_down(KEY_UP) or key_down(KEY_W)) my_y += speed;
	if (key_down(KEY_DOWN) or key_down(KEY_S)) my_y -= speed;
	if (key_down(KEY_LEFT) or key_down(KEY_A)) my_x -= speed;
	if (key_down(KEY_RIGHT) or key_down(KEY_D)) my_x += speed;
	
	// Report position
	if (key_pressed(KEY_P)) {
		speak("Position: " + round(my_x, 1) + ", " + round(my_y, 1));
	}
	
	// List nearby players
	if (key_pressed(KEY_L)) {
		string[]@ keys = remote_players.get_keys();
		if (keys.length() == 0) {
			speak("No other players nearby");
		} else {
			for (uint i = 0; i < keys.length(); i++) {
				remote_player@ p;
				if (remote_players.get(keys[i], @p)) {
					float dist = sqrt(pow(p.x - my_x, 2) + pow(p.y - my_y, 2));
					speak(p.name + " at distance " + round(dist, 1));
				}
			}
		}
	}
	
	// Chat
	if (key_pressed(KEY_RETURN)) {
		string message = input_box("Chat", "Message:", "");
		if (!message.empty()) {
			client.send(server_id, "CHAT|" + message, 1, true);
		}
	}
}

void handle_server_message(const string&in message, uint channel) {
	string[]@ parts = message.split("|");
	if (parts.length() == 0) return;
	
	if (parts[0] == "WELCOME" and parts.length() >= 2) {
		my_id = parse_int(parts[1]);
		// Set our name
		client.send(server_id, "NAME|" + my_name, 0, true);
	}
	else if (parts[0] == "PLAYER" and parts.length() >= 5) {
		uint64 pid = parse_int(parts[1]);
		if (pid != my_id) {
			remote_player@ p = remote_player();
			p.peer_id = pid;
			p.name = parts[2];
			p.x = parse_float(parts[3]);
			p.y = parse_float(parts[4]);
			remote_players.set("" + pid, @p);
			speak(p.name + " joined");
		}
	}
	else if (parts[0] == "LEAVE" and parts.length() >= 2) {
		uint64 pid = parse_int(parts[1]);
		remote_player@ p;
		if (remote_players.get("" + pid, @p)) {
			speak(p.name + " left");
			remote_players.delete("" + pid);
		}
	}
	else if (parts[0] == "POS" and parts.length() >= 4) {
		uint64 pid = parse_int(parts[1]);
		if (pid != my_id) {
			remote_player@ p;
			if (remote_players.get("" + pid, @p)) {
				p.x = parse_float(parts[2]);
				p.y = parse_float(parts[3]);
			}
		}
	}
	else if (parts[0] == "CHAT" and parts.length() >= 3) {
		speak(parts[1] + " says: " + parts[2]);
	}
	else if (parts[0] == "NAME" and parts.length() >= 3) {
		uint64 pid = parse_int(parts[1]);
		remote_player@ p;
		if (remote_players.get("" + pid, @p)) {
			p.name = parts[2];
		}
	}
}
```

## HTTP Requests

NVGT provides simple functions for making HTTP requests as well as full HTTP client classes for more control.

### Simple HTTP Functions

```nvgt
void main() {
	// Simple GET request
	string response = url_get("https://api.example.com/data");
	if (!response.empty()) {
		println("Response: " + response);
	}
	
	// Simple POST request
	string post_data = "name=test&value=123";
	string result = url_post("https://api.example.com/submit", post_data);
	println("Result: " + result);
}
```

### Asynchronous HTTP Requests

For non-blocking HTTP requests, use the `async` class:

```nvgt
void main() {
	show_window("Async HTTP");
	
	// Start an async HTTP request
	async<string> request(url_get, "https://api.example.com/data");
	
	// Do other things while waiting
	while (!request.complete) {
		wait(5);
		println("Waiting for response...");
		if (key_pressed(KEY_ESCAPE)) return;
	}
	
	if (request.failed) {
		println("Request failed: " + request.exception);
	} else {
		println("Response: " + request.value);
	}
}
```

### HTTP Client Classes

For full control over HTTP requests, use `http_client` and `https_client`:

```nvgt
void main() {
	// Create HTTPS client (port 443 by default)
	https_client@ client = https_client("api.github.com");
	
	// Create a request
	http_request@ request = http_request("GET", "/users/octocat");
	request.set_host("api.github.com");
	request["User-Agent"] = "NVGT-App";  // Set headers
	
	// Send the request
	datastream@ body_stream = client.send_request(request);
	
	// Receive the response
	http_response@ response = http_response();
	datastream@ response_stream = client.receive_response(response);
	
	// Read the response body
	string body = response_stream.read();
	
	println("Status: " + response.status);
	println("Body: " + body);
}
```

## WebSockets

For real-time bidirectional communication with web servers:

```nvgt
void main() {
	show_window("WebSocket Demo");
	
	// Upgrade an HTTPS client session into a WebSocket connection
	https_client@ client = https_client("echo.websocket.org");
	http_request@ req = http_request(HTTP_GET, "/");
	http_response@ resp = http_response();
	web_socket@ ws = web_socket(client, req, resp);
	
	if (@ws == null) {
		alert("Error", "Failed to connect to WebSocket server");
		return;
	}
	
	println("Connected to WebSocket server");
	
	// Send a text frame
	ws.send_frame("Hello, WebSocket!", WS_FRAME_TEXT);
	
	while (true) {
		wait(5);
		
		// Check for incoming frames when data is available
		if (ws.available > 0) {
			int flags = 0;
			string message = ws.receive_frame(flags);
			if (!message.empty()) {
				println("Received: " + message);
			}
		}
		
		// Send on space press
		if (key_pressed(KEY_SPACE)) {
			ws.send_frame("Test message " + ticks(), WS_FRAME_TEXT);
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
	
	ws.shutdown(WS_NORMAL_CLOSE);
}
```

## Best Practices

### Network Protocol Design

1. **Use a message format**: Define a consistent format for all messages (e.g., "TYPE|data1|data2").

2. **Version your protocol**: Include a version number in your handshake so clients and servers can detect compatibility.

3. **Validate all input**: Never trust data from the network. Validate everything before using it.

4. **Handle disconnections gracefully**: Players will lose connection. Design your game to handle this smoothly.

### Performance

1. **Minimize bandwidth**: Send only what's necessary. Use unreliable messages for frequently updated data like positions.

2. **Batch updates**: Don't send a network message for every tiny change. Accumulate changes and send them periodically.

3. **Use channels wisely**: Separate critical data from optional data using different channels.

4. **Compress when appropriate**: Enable packet compression for large messages, but it may not help for small ones.

### Security

1. **Validate on the server**: The server is authoritative. Never trust the client to enforce rules.

2. **Sanitize text input**: User-provided text (names, chat) should be sanitized before displaying or broadcasting.

3. **Rate limit**: Prevent clients from flooding the server with messages.

4. **Consider encryption**: For sensitive data, consider encrypting your message payloads.

## Conclusion

NVGT's networking capabilities make it straightforward to create multiplayer games and internet-connected applications. The ENet library provides reliable, fast UDP networking perfect for real-time games, while HTTP and WebSocket support enable integration with web services and APIs.

Start with simple client-server communication and gradually add complexity as your project requires. Test thoroughly with multiple clients and poor network conditions to ensure your game handles real-world scenarios gracefully.

For more details on specific classes and methods, consult the reference documentation for `network`, `network_event`, `http_client`, and `web_socket`.
