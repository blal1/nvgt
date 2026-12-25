# Online Game Project - The Harbor
In this project you build a small online world and learn how to keep it running. It has a harbor with a pier, a square, a tavern, a lighthouse and a beach. Players create an account, walk around, hear the steps of others on wood, stone and sand, talk aloud or in private, pick up things and give them away. When they come back the next day, they stand where they left, and still carry the lantern.

The tutorial about networking and multiplayer shows how two programs exchange messages, and builds a server on which players run around and chat. This project begins where that one ends. Its subject is everything that makes the difference between an example and a game that strangers can use for years: accounts, data that survives a crash, rules for people who behave badly, tests, logs, updates, and a rented computer on which all of this runs. Read the tutorial first if you don't know yet what a peer, an event or a reliable message is.

You need a day or two for the whole project. All programs are complete, and you can run each one as soon as you have read about it. None of them needs a sound file.

The four programs and their settings are also in the folder `extra/samples/harbor` of the NVGT source repository, exactly as they are printed here. If you change one of them in the repository, change this page as well. The test case `test/case/samples.nvgt` compares them, and can also play through the harbor as step 6 describes.

## The plan
### Four programs
* `harbor_office.nvgt` is the office. It knows the accounts and checks passwords.
* `harbor_world.nvgt` is the world. It knows the map, the players and the things, and decides everything that happens.
* `harbor_test.nvgt` is a test. It plays through the rules by itself and complains if one is broken.
* `harbor.nvgt` is the game that the players get.

The first two run on the server, the last one on the computers of the players.

### Why the office is a program of its own
The world uses the `network` class, which is fast but doesn't encrypt anything. Somebody in the same wireless network could read a password that is sent through it. The office uses http, and a web server in front of it can add the encryption that every browser uses too.

There is a second reason. Checking a password takes about a tenth of a second, because it is slow on purpose. If the world did this, all players would stand still for a moment whenever somebody logs in. In the office, nobody notices.

So logging in works like the cloakroom of a theater:

1. The game sends the name and the password to the office, over an encrypted connection.
2. The office checks them and answers with a ticket, a long random text that is valid for one minute and only once.
3. The game connects to the world and shows the ticket.
4. The world asks the office who this ticket belongs to. Both run on the same computer, so nobody else hears that.

If somebody listens to the connection to the world, they see a ticket that has already been used.

One thing remains open, and you should know it: the messages of the world itself, including private ones, are not encrypted. Tell your players, as you would tell them that a postcard can be read.

### What the world decides
The client asks and the server decides. The game never says "I am at 20, 15", but "I would like to go north". The server knows where the player is, whether there is water to the north, and how long ago the last step was. A modified client can ask for anything, but it won't walk through walls.

### The folder
Make a folder for the server with this file, called `harbor.json`, or copy the folder `extra/samples/harbor`:

```
{
	"office_port": 28090,
	"world_port": 28091,
	"public": false,
	"secret": "put 32 or more characters here",
	"admins": ["Kim"],
	"moderators": []
}
```

Both servers read it. As long as `public` is false, the world only accepts connections from the same computer. The secret is how the office recognizes the world. The office refuses to start with a short one, and suggests a good one. Replace Kim by the name that you want to use yourself.

The names of administrators are in this file and nowhere else. If the rank was part of the data of each player, a single mistake in the code that changes this data could make somebody an administrator.

## Step 1: A map made of rectangles
The harbor consists of areas. Each one is a rectangle with a name, a kind of ground and a description. Every place that belongs to no area is water or a wall. That is a very simple map, but it can describe surprisingly much, and it fits in a few lines.

This small program lets somebody walk a fixed route and tells what they would hear:

```nvgt
// Step 1: a walk through the harbor.
#pragma console
class area {
	string name, ground;
	int left, right, bottom, top;
	area(const string&in name, const string&in ground, int left, int right, int bottom, int top) {
		this.name = name;
		this.ground = ground;
		this.left = left;
		this.right = right;
		this.bottom = bottom;
		this.top = top;
	}
	bool contains(int x, int y) const { return x >= left && x <= right && y >= bottom && y <= top; }
}
area@[] areas = {
	area("the pier", "wood", 18, 21, 0, 9),
	area("the square", "stone", 10, 29, 10, 19),
	area("the tavern", "carpet", 2, 9, 12, 17)
};

area@ area_at(int x, int y) {
	for (uint i = 0; i < areas.length(); i++) {
		if (areas[i].contains(x, y)) return areas[i];
	}
	return null;
}

void main() {
	int x = 19, y = 8;
	string route = "nnnnnnwwwwwwwwwws";
	string place = area_at(x, y).name;
	println("You begin on " + place + ".");
	for (uint i = 0; i < route.length(); i++) {
		int new_x = x, new_y = y;
		if (route[i] == "n") new_y++;
		if (route[i] == "s") new_y--;
		if (route[i] == "e") new_x++;
		if (route[i] == "w") new_x--;
		area@ a = area_at(new_x, new_y);
		if (@a == null) {
			println("Bump! There is no way.");
			continue;
		}
		x = new_x;
		y = new_y;
		if (a.name != place) println("You come to " + a.name + ".");
		place = a.name;
		println("A step on " + a.ground + " at " + x + ", " + y);
	}
}
```

X grows to the east and y to the north. The pier ends at y 9 and the square begins at y 10, so you can walk from one to the other. The tavern touches the square only between y 12 and y 17, and that is its door.

Change the route and see where you end up. Then add the lighthouse: a metal floor from x 30 to 36 and y 13 to 16.

## Step 2: Files that survive a power cut
A server that runs for months will be interrupted at the worst moment sooner or later. If that moment is while a file is being written, half a file remains, and a player has lost everything.

The remedy is an order of three steps. Write the new data to another file. When that is complete, delete the old one. Then give the new one its name. Whatever moment you choose for the interruption, one complete file is there.

```nvgt
// Step 2: writing files so that there is always a complete one.
#pragma console
bool save_file(const string&in name, const string&in text) {
	if (!file_put_contents(name + ".new", text)) return false;
	file_delete(name);
	return file_move(name + ".new", name);
}

// Returns an empty string if there is no such file.
string load_file(const string&in name) {
	if (!file_exists(name) && file_exists(name + ".new")) file_move(name + ".new", name);
	return file_exists(name) ? file_get_contents(name) : "";
}

void main() {
	save_file("step2.json", """{"x": 19, "y": 2}""");
	println("Saved: " + load_file("step2.json"));
	// The power fails while the new file is being written.
	file_put_contents("step2.json.new", """{"x": 2""");
	println("After the first accident: " + load_file("step2.json"));
	// The power fails between deleting and renaming.
	file_put_contents("step2.json.new", """{"x": 20, "y": 2}""");
	file_delete("step2.json");
	println("After the second accident: " + load_file("step2.json"));
	file_delete("step2.json");
}
```

In the first accident the old data is still there. In the second one the new data was already complete, and `load_file` finds it.

`file_move` doesn't replace a file that exists, which is why the old one is deleted first.

Two more rules of the harbor belong here. Each player has a file of their own, so an error in one of them affects one person. And if a file is damaged, the server says so and refuses to go on with this player. The tempting alternative, to begin with fresh data, would overwrite something that you might still have repaired by hand.

A database is the other good way to store players. The page about data files and databases shows how, and it is worth it when you have thousands of players or want to ask questions such as who hasn't been here for a year. For a harbor, files have a charm: you can open them in an editor.

## Step 3: The office
Save this as `harbor_office.nvgt` in the folder with `harbor.json`, and start it in a terminal.

```nvgt
// harbor_office.nvgt: accounts and logins.
#pragma console
class limiter {
	private dictionary counts;
	private timer window;
	private int limit, milliseconds;
	limiter(int limit, int milliseconds) {
		this.limit = limit;
		this.milliseconds = milliseconds;
	}
	bool allow(const string&in key) {
		if (window.elapsed > milliseconds) {
			window.restart();
			counts.delete_all();
		}
		int count = 0;
		counts.get(key, count);
		counts.set(key, count + 1);
		return count < limit;
	}
}

class ticket {
	string name;
	uint64 made;
	ticket(const string&in name) {
		this.name = name;
		made = ticks();
	}
}

const uint TICKET_LIFE = 60000;
int port = 0;
string secret, dummy_hash;
dictionary tickets; // The key is the hash of the ticket.
limiter logins_by_address(30, 600000), logins_by_name(10, 600000), registrations(5, 3600000);

void main() {
	if (!read_config()) {
		exit(1);
		return;
	}
	directory_create("data/accounts");
	dummy_hash = password_hash("nobody has this password");
	http_server server;
	server.max_body_size = 2000;
	if (!server.start(socket_address("127.0.0.1", port))) {
		println("Port " + port + " can't be used.");
		exit(1);
		return;
	}
	log("The office is open on port " + port);
	timer cleaning;
	while (!file_exists("data/office.stop")) {
		if (cleaning.elapsed > 10000) {
			cleaning.restart();
			forget_old_tickets();
		}
		http_server_request@ r = server.get_request(50 * MILLISECONDS);
		if (@r == null) continue;
		try {
			handle(r);
		} catch {
			log("Error in " + r.path + ": " + get_exception_info());
			if (!r.answered) r.respond("Something went wrong here.", 500);
		}
	}
	file_delete("data/office.stop");
	log("The office is closed");
}

bool read_config() {
	try {
		json_object@ config = parse_json(file_get_contents("harbor.json"));
		port = config["office_port"];
		secret = string(config["secret"]);
	} catch {
		println("harbor.json can't be read: " + get_exception_info());
		return false;
	}
	if (secret.length() < 32) {
		println("The secret in harbor.json needs at least 32 characters. Here is one: " + string_to_hex(random_bytes(32)));
		return false;
	}
	return true;
}

void handle(http_server_request@ r) {
	if (r.path == "/status" && r.method == "GET") send_status(r);
	else if (r.method != "POST") r.respond("There is nothing here.", 404);
	else if (r.path == "/register") register_account(r);
	else if (r.path == "/login") login(r);
	else if (r.path == "/redeem") redeem(r);
	else r.respond("There is nothing here.", 404);
}

// The address of the player. All requests come from the proxy, which adds the real address at the end of this header.
string real_address(http_server_request@ r) {
	string[]@ list = r.get_header("X-Forwarded-For").split(",");
	if (list.empty()) return r.client_address.host;
	return list[list.length() - 1].trim_whitespace();
}

bool valid_name(const string&in name) { return regexp_match(name, "^[A-Za-z][A-Za-z0-9]{1,15}$"); }
string account_file(const string&in name) { return "data/accounts/p_" + name.lower() + ".json"; }

void register_account(http_server_request@ r) {
	string name = r.get_parameter("name"), password = r.get_parameter("password");
	if (!valid_name(name)) r.respond("A name has 2 to 16 letters and digits and begins with a letter.", 422);
	else if (password.length() < 8 || password.length() > 200) r.respond("The password must have 8 to 200 characters.", 422);
	else if (file_exists(account_file(name))) r.respond("This name is taken.", 409);
	else if (!registrations.allow(real_address(r))) r.respond("Too many new accounts. Please try again in an hour.", 429);
	else {
		json_object account = {{"name", name}, {"hash", password_hash(password)}, {"created", now()}};
		string path = account_file(name);
		if (!file_put_contents(path + ".new", account.stringify()) || !file_move(path + ".new", path)) {
			log("The account of " + name + " could not be saved!");
			r.respond("The account could not be saved.", 500);
			return;
		}
		log("New account: " + name);
		r.respond("Welcome to the harbor, " + name + ".", 201);
	}
}

void login(http_server_request@ r) {
	string name = r.get_parameter("name"), password = r.get_parameter("password");
	if (!valid_name(name) || password.length() > 200) {
		r.respond("The name or the password is wrong.", 403);
		return;
	}
	bool address_allowed = logins_by_address.allow(real_address(r));
	if (!address_allowed || !logins_by_name.allow(name.lower())) {
		r.respond("Too many attempts. Please wait ten minutes.", 429);
		return;
	}
	string hash = dummy_hash, spelling;
	bool exists = file_exists(account_file(name));
	if (exists) {
		json_object@ account = parse_json(file_get_contents(account_file(name)));
		hash = string(account["hash"]);
		spelling = string(account["name"]);
	}
	bool right = password_verify(password, hash); // Takes the same time if there is no such account.
	if (!exists || !right) {
		log("Failed login for " + name.lower());
		r.respond("The name or the password is wrong.", 403);
		return;
	}
	string token = string_to_hex(random_bytes(32));
	if (token.length() != 64) throw("no random numbers");
	tickets.set(string_hash_sha256(token), @ticket(spelling));
	r.respond(token);
}

// Only for the game server: exchanges a ticket for the name of the player.
void redeem(http_server_request@ r) {
	if (string_hash_sha256(r.get_header("X-Harbor-Secret")) != string_hash_sha256(secret)) {
		log("Somebody tried to redeem a ticket without the secret.");
		r.respond("There is nothing here.", 404);
		return;
	}
	string key = string_hash_sha256(r.get_parameter("ticket"));
	ticket@ t;
	if (!tickets.get(key, @t) || ticks() - t.made > TICKET_LIFE) {
		r.respond("This ticket isn't valid.", 403);
		return;
	}
	tickets.delete(key); // It can be used once.
	r.respond(t.name);
}

void send_status(http_server_request@ r) {
	int players = 0;
	int64 written = 0;
	try {
		json_object@ status = parse_json(file_get_contents("data/status.json"));
		players = status["players"];
		written = status["time"];
	} catch {}
	if (now() - written > 30) r.respond("The harbor is closed.", 503);
	else r.respond("The harbor is open. Players: " + players + ".");
}

void forget_old_tickets() {
	string[]@ keys = tickets.get_keys();
	for (uint i = 0; i < keys.length(); i++) {
		ticket@ t;
		if (tickets.get(keys[i], @t) && ticks() - t.made > TICKET_LIFE) tickets.delete(keys[i]);
	}
}

int64 now() { return int64(timestamp()) / 1000000; } // Seconds since 1970.

void log(const string&in text) {
	string line = timestamp().format("%Y-%m-%d %H:%M:%S") + " " + text;
	println(line);
	directory_create("logs");
	file_put_contents("logs/office-" + line.substr(0, 10) + ".log", line + "\n", true);
}
```

### What it answers
* `/register` creates an account from the fields name and password.
* `/login` answers with a ticket.
* `/redeem` tells the world whose ticket it is. Without the secret it pretends not to exist.
* `/status` tells anybody how many players are online. It also shows you from your phone whether the harbor is alive.

You can try it before there is a game. If you have curl, enter this in a second terminal:

```
curl -d "name=Kim&password=seven+quiet+wolves" http://127.0.0.1:28090/register
curl -d "name=Kim&password=seven+quiet+wolves" http://127.0.0.1:28090/login
```

### The details that matter
**File names.** The name of a player becomes part of the name of a file. The check in `valid_name` keeps out dots and slashes, with which somebody could reach other files. The `p_` in front makes sure that a player can be called Con, a name that Windows doesn't allow for files. Lower case makes Kim and KIM the same account on every system.

**One answer for two mistakes.** A wrong name and a wrong password give the same answer after the same time. For a name that doesn't exist, the password is checked against a hash that fits nothing. Otherwise the office would tell everybody which names exist.

The registration has to say that a name is taken, so names aren't really secret here. In a game where everybody can see who is online that is no loss. If your accounts used mail addresses, it would be.

**Limits.** Ten attempts in ten minutes for each account and thirty for each address stop people who guess. The price is that a joker can lock somebody out for ten minutes by typing wrong passwords for their name. That is annoying, but better than the alternative.

**The address behind the proxy.** Later, all requests will come from a web server on the same computer. It writes the address of the player at the end of the X-Forwarded-For header. Only the last entry can be trusted, since everything before it may have been written by the client.

**Stopping.** The loop ends when a file called `data/office.stop` appears. That is a primitive way to talk to a program, but it works on every system, from every script, and without another open port.

## Step 4: The world
This is the longest program of the project. Save it as `harbor_world.nvgt` in the same folder. Look through it once without trying to understand each line. The sections that follow go through it topic by topic.

```nvgt
// harbor_world.nvgt: the game server.
#pragma console
#pragma plugin systemd_notify
const string PROTOCOL = "1";
const uint MAX_PLAYERS = 100;
const int SEE_DISTANCE = 12, SAY_DISTANCE = 10, SHOUT_DISTANCE = 40, STEP_TIME = 200;

// The map.
class area {
	string name, ground, description;
	int left, right, bottom, top;
	area(const string&in name, const string&in ground, int left, int right, int bottom, int top, const string&in description) {
		this.name = name;
		this.ground = ground;
		this.left = left;
		this.right = right;
		this.bottom = bottom;
		this.top = top;
		this.description = description;
	}
	bool contains(int x, int y) const { return x >= left && x <= right && y >= bottom && y <= top; }
}
area@[] areas;

void make_map() {
	areas.insert_last(area("the pier", "wood", 18, 21, 0, 9, "Boards above dark water. The square is to the north."));
	areas.insert_last(area("the square", "stone", 10, 29, 10, 19, "The middle of the harbor. The tavern is to the west, the lighthouse to the east, the pier to the south and the beach to the north."));
	areas.insert_last(area("the tavern", "carpet", 2, 9, 12, 17, "It is warm in here. The door to the square is to the east."));
	areas.insert_last(area("the lighthouse", "metal", 30, 36, 13, 16, "An iron floor that rings under your feet. The square is to the west."));
	areas.insert_last(area("the beach", "sand", 8, 31, 20, 26, "Sand as far as the rocks. The square is to the south."));
}

area@ area_at(int x, int y) {
	for (uint i = 0; i < areas.length(); i++) {
		if (areas[i].contains(x, y)) return areas[i];
	}
	return null; // Water or a wall.
}

int distance(int x1, int y1, int x2, int y2) {
	int dx = abs(x1 - x2), dy = abs(y1 - y2);
	return dx > dy ? dx : dy;
}

// Limits.
class bucket {
	double tokens, capacity, per_second;
	uint64 updated;
	bucket(double capacity, double per_second) {
		tokens = this.capacity = capacity;
		this.per_second = per_second;
		updated = ticks();
	}
	bool take(double cost = 1) {
		uint64 now = ticks();
		tokens += (now - updated) / 1000.0 * per_second;
		if (tokens > capacity) tokens = capacity;
		updated = now;
		if (tokens < cost) return false;
		tokens -= cost;
		return true;
	}
}

// Players and things.
class player {
	uint64 peer;
	string address;
	timer connected;
	http@ checking; // The question to the office, as long as it isn't answered.
	bool joined = false, leaving = false, dirty = false;
	string id, name;
	int x = 19, y = 2;
	uint64 next_step = 0;
	int64 muted_until = 0;
	string[] ignored; // Names in lower case.
	dictionary seen; // The ids of the players that this one knows to be near.
	bucket messages(40, 20), chat(5, 0.5);
	player(uint64 peer, const string&in address) {
		this.peer = peer;
		this.address = address;
	}
	string key { get const { return name.lower(); } }
}

class thing {
	string id, name;
	int x, y;
	string owner; // The key of the player who carries it, or empty if it lies on the ground.
	thing(const string&in id, const string&in name, int x, int y) {
		this.id = id;
		this.name = name;
		this.x = x;
		this.y = y;
	}
}

network net;
player@[] players;
thing@[] things;
bool things_dirty = false;
int last_id = 0;
int port = 0, office_port = 0;
bool is_public = false;
string secret;
string[] admins, moderators;

void main() {
	try {
		run();
	} catch {
		log("The server has failed: " + get_exception_info());
		save_everything();
		exit(1); // Not 0, so that it is started again.
	}
}

void run() {
	directory_create("data/players");
	make_map();
	read_config();
	load_things();
	file_delete("data/world.stop");
	bool open = is_public ? net.setup_server(port, 1, MAX_PLAYERS + 10) : net.setup_local_server(port, 1, MAX_PLAYERS + 10);
	if (!open) throw("port " + port + " can't be used");
	log("The harbor is open on port " + port);
	systemd_notify("READY=1");
	write_status();
	timer saving, status, stop_check, daily;
	delete_old_logs();
	while (true) {
		const network_event@ e = net.request(5);
		while (e.type != event_none) {
			handle_event(e);
			@e = net.request();
		}
		check_logins();
		if (saving.elapsed > 15000) {
			saving.restart();
			save_everything();
		}
		if (status.elapsed > 10000) {
			status.restart();
			write_status();
			systemd_notify("WATCHDOG=1\nSTATUS=" + count_joined() + " players");
		}
		if (daily.elapsed > 86400000) {
			daily.restart();
			delete_old_logs();
		}
		if (stop_check.elapsed > 500) {
			stop_check.restart();
			if (file_exists("data/world.stop")) break;
		}
	}
	systemd_notify("STOPPING=1");
	log("The harbor is closing");
	save_everything();
	while (!players.empty()) disconnect(players[0], "The harbor is closing for a moment. Please come back soon.");
	timer goodbye;
	while (net.connected_peers > 0 && goodbye.elapsed < 2000) net.request(10);
	net.destroy();
	file_delete("data/status.json");
	file_delete("data/world.stop");
}

void read_config() {
	json_object@ config = parse_json(file_get_contents("harbor.json"));
	port = config["world_port"];
	office_port = config["office_port"];
	is_public = bool(config["public"]);
	secret = string(config["secret"]);
	read_names(config.get_array("admins"), admins);
	read_names(config.get_array("moderators"), moderators);
}

void read_names(json_array@ list, string[]& names) {
	names.resize(0);
	for (uint i = 0; @list != null && i < list.length(); i++) names.insert_last(string(list[i]).lower());
}

// 0 for players, 1 for moderators, 2 for administrators.
int rank(const string&in key) {
	if (admins.find(key) >= 0) return 2;
	return moderators.find(key) >= 0 ? 1 : 0;
}

// Finding and telling.
player@ find_peer(uint64 peer) {
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].peer == peer) return players[i];
	}
	return null;
}

player@ find_player(const string&in name) {
	string key = name.lower();
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined && players[i].key == key) return players[i];
	}
	return null;
}

int count_joined() {
	int count = 0;
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined) count++;
	}
	return count;
}

void send(player@ p, const string&in message) { net.send_reliable(p.peer, message, 0); }
void inform(player@ p, const string&in text) { send(p, "info\t" + text); }

void send_near(int x, int y, int range, const string&in message) {
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined && distance(x, y, players[i].x, players[i].y) <= range) send(players[i], message);
	}
}

// Connections.
void handle_event(const network_event@ e) {
	if (e.type == event_connect) {
		string address = net.get_peer_address(e.peer_id);
		int same = 0;
		for (uint i = 0; i < players.length(); i++) {
			if (players[i].address == address) same++;
		}
		player p(e.peer_id, address);
		players.insert_last(p);
		if (same >= 8) disconnect(p, "Too many connections from your address.");
		return;
	}
	player@ p = find_peer(e.peer_id);
	if (@p == null) return; // It has been disconnected already.
	if (e.type == event_disconnect || e.type == event_disconnect_timeout) remove(p);
	else if (e.type == event_receive) {
		if (!p.messages.take()) {
			if (p.messages.tokens < 0.5) disconnect(p, "Your game sends too much.");
			return;
		}
		try {
			handle_message(p, e.message);
		} catch {
			log("Error in a message of " + p.name + ": " + get_exception_info() + "\n" + e.message.substr(0, 200).escape());
			disconnect(p, "Something went wrong. Please connect again.");
		}
	}
}

void disconnect(player@ p, const string&in reason) {
	send(p, "end\t" + reason);
	net.disconnect_peer_softly(p.peer); // After what has been sent has arrived.
	remove(p);
}

void remove(player@ p) {
	int index = players.find_by_ref(p);
	if (index < 0) return;
	players.remove_at(index);
	if (!p.joined) return;
	p.joined = false;
	save_player(p);
	for (uint i = 0; i < players.length(); i++) {
		if (!players[i].seen.delete(p.id)) continue;
		send(players[i], "gone\t" + p.id + "\t" + p.name);
	}
	log(p.name + " has left");
}

// Asks the office who has sent a ticket. The answer arrives later.
void begin_login(player@ p, const string&in ticket) {
	@p.checking = http();
	p.checking.max_retries = 1;
	p.checking.receive_timeout = 5000;
	if (!p.checking.post("http://127.0.0.1:" + office_port + "/redeem", "ticket=" + ticket, {{"X-Harbor-Secret", secret}, {"Content-Type", "application/x-www-form-urlencoded"}})) disconnect(p, "The office doesn't answer.");
}

void check_logins() {
	for (int i = int(players.length()) - 1; i >= 0; i--) {
		player@ p = players[i];
		if (p.joined) continue;
		if (@p.checking == null) {
			if (p.connected.elapsed > 10000) disconnect(p, "You have not logged in.");
			continue;
		}
		if (!p.checking.complete) continue;
		int status = p.checking.status_code;
		string name = p.checking.response_body;
		@p.checking = null;
		if (status == 403) disconnect(p, "The login has expired. Please log in again.");
		else if (status != 200 || !regexp_match(name, "^[A-Za-z][A-Za-z0-9]{1,15}$")) {
			log("The office answered with status " + status);
			disconnect(p, "Logins aren't possible at the moment.");
		} else join_game(p, name);
	}
}

void join_game(player@ p, const string&in name) {
	player@ old = find_player(name);
	if (@old != null) disconnect(old, "You have connected from somewhere else.");
	p.name = name;
	int64 banned_until = 0;
	string ban_reason;
	if (!load_player(p, banned_until, ban_reason)) {
		disconnect(p, "Your player can't be loaded. Please write to the administrator.");
		return;
	}
	if (banned_until > now()) {
		disconnect(p, "You are banned until " + date(banned_until) + ". Reason: " + ban_reason);
		return;
	}
	if (count_joined() >= int(MAX_PLAYERS) && rank(p.key) == 0) {
		disconnect(p, "The harbor is full. Please try again later.");
		return;
	}
	if (@area_at(p.x, p.y) == null) { // The map has changed since the last visit.
		p.x = 19;
		p.y = 2;
	}
	p.id = "" + (++last_id);
	p.joined = true;
	send(p, "welcome\t" + p.id + "\t" + p.name + "\t" + rank(p.key));
	send_place(p, true);
	for (uint i = 0; i < things.length(); i++) {
		if (things[i].owner == p.key) send(p, "have\t" + things[i].name);
		else if (things[i].owner.empty()) send(p, thing_message(things[i]));
	}
	update_sight(p);
	log(p.name + " has come in from " + p.address);
}

// Messages from players.
void handle_message(player@ p, const string&in message) {
	if (message.length() > 1500 || !utf8valid(message, false)) return;
	string[]@ f = message.split("\t", true, true);
	uint count = f.length();
	string command = count > 0 ? f[0] : "";
	if (!p.joined) {
		if (command != "join" || count != 3 || @p.checking != null) return;
		if (f[1] != PROTOCOL) disconnect(p, "This version of the game is too old or too new. Please download the current one.");
		else if (!regexp_match(f[2], "^[0-9a-f]{64}$")) disconnect(p, "The login isn't valid.");
		else begin_login(p, f[2]);
		return;
	}
	if (command == "walk" && count == 2) walk(p, f[1]);
	else if (command == "say" && count == 2) talk(p, clean(f[1]), SAY_DISTANCE, "said");
	else if (command == "shout" && count == 2) talk(p, clean(f[1]), SHOUT_DISTANCE, "shouted");
	else if (command == "tell" && count == 3) tell(p, f[1], clean(f[2]));
	else if (command == "ignore" && count == 2) ignore(p, f[1]);
	else if (command == "who") who(p);
	else if (command == "take") take(p);
	else if (command == "drop" && count == 2) drop(p, f[1]);
	else if (command == "give" && count == 3) give(p, f[1], f[2]);
	else if (command == "use" && count == 2) use(p, f[1]);
	else if (command == "report" && count == 3) report(p, f[1], clean(f[2]));
	else if (command == "mod" && count == 5) moderate(p, f[1], f[2], f[3], clean(f[4]));
	else inform(p, "The server doesn't know this command.");
}

string clean(const string&in text) {
	string result = regexp_replace(text, "[\\x00-\\x1f\\x7f]+", " ").trim_whitespace();
	if (result.length() <= 300) return result;
	result.resize(300);
	while (!utf8valid(result, false)) result.resize(result.length() - 1);
	return result;
}

// Walking and hearing.
void walk(player@ p, const string&in direction) {
	int x = p.x, y = p.y;
	if (direction == "n") y++;
	else if (direction == "s") y--;
	else if (direction == "e") x++;
	else if (direction == "w") x--;
	else return;
	uint64 time = ticks();
	if (time < p.next_step) {
		send_place(p, false); // Too fast. The game should know where it really is.
		return;
	}
	// A step that arrives up to 100 milliseconds late doesn't delay the next one.
	p.next_step = (p.next_step + 100 > time ? p.next_step : time) + STEP_TIME;
	area@ target = area_at(x, y), before = area_at(p.x, p.y);
	if (@target == null) {
		send_near(p.x, p.y, SEE_DISTANCE, "bump\t" + p.id + "\t" + p.x + "\t" + p.y);
		return;
	}
	p.x = x;
	p.y = y;
	p.dirty = true;
	if (@target != @before) send_place(p, true);
	update_sight(p);
	send(p, step_message(p, target));
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined && players[i].seen.exists(p.id)) send(players[i], step_message(p, target));
	}
}

string step_message(player@ p, area@ a) { return "step\t" + p.id + "\t" + p.x + "\t" + p.y + "\t" + a.ground; }

void send_place(player@ p, bool describe) {
	area@ a = area_at(p.x, p.y);
	send(p, "place\t" + p.x + "\t" + p.y + "\t" + a.name + "\t" + (describe ? a.description : ""));
}

// Tells everybody who has come near or gone away because p has moved.
void update_sight(player@ p) {
	for (uint i = 0; i < players.length(); i++) {
		player@ other = players[i];
		if (!other.joined || @other == @p) continue;
		bool near = distance(p.x, p.y, other.x, other.y) <= SEE_DISTANCE;
		if (near == p.seen.exists(other.id)) continue;
		see(p, other, near);
		see(other, p, near);
	}
}

void see(player@ who, player@ whom, bool near) {
	if (near) {
		who.seen.set(whom.id, true);
		send(who, "near\t" + whom.id + "\t" + whom.name + "\t" + whom.x + "\t" + whom.y);
	} else {
		who.seen.delete(whom.id);
		send(who, "away\t" + whom.id + "\t" + whom.name);
	}
}

// Talking.
bool may_talk(player@ p, const string&in text) {
	if (text.empty()) return false;
	if (p.muted_until > now()) inform(p, "You can't talk until " + date(p.muted_until) + ".");
	else if (!p.chat.take()) inform(p, "Not so fast, please.");
	else return true;
	return false;
}

void talk(player@ p, const string&in text, int range, const string&in kind) {
	if (!may_talk(p, text)) return;
	log_chat(p.name + " " + kind + ": " + text);
	for (uint i = 0; i < players.length(); i++) {
		player@ other = players[i];
		if (!other.joined || other.ignored.find(p.key) >= 0 || distance(p.x, p.y, other.x, other.y) > range) continue;
		send(other, kind + "\t" + p.name + "\t" + p.x + "\t" + p.y + "\t" + text);
	}
}

void tell(player@ p, const string&in name, const string&in text) {
	if (!may_talk(p, text)) return;
	player@ other = find_player(name);
	if (@other == null) {
		inform(p, "There is nobody with this name here.");
		return;
	}
	if (other.ignored.find(p.key) < 0) send(other, "told\t" + p.name + "\t" + text);
	inform(p, "To " + other.name + ": " + text); // Also if they ignore this player, who need not know it.
}

void ignore(player@ p, const string&in name) {
	string key = name.lower();
	int index = p.ignored.find(key);
	if (index >= 0) {
		p.ignored.remove_at(index);
		inform(p, "You hear " + key + " again.");
	} else if (!regexp_match(key, "^[a-z][a-z0-9]{1,15}$") || key == p.key || p.ignored.length() >= 100) inform(p, "That isn't possible.");
	else {
		p.ignored.insert_last(key);
		inform(p, "You no longer hear " + key + ".");
	}
	p.dirty = true;
}

void who(player@ p) {
	string[] names;
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined) names.insert_last(players[i].name);
	}
	names.sort_ascending();
	inform(p, names.length() + " here: " + join(names, ", "));
}

// Things.
string thing_message(thing@ t) { return "thing\t" + t.id + "\t" + t.name + "\t" + t.x + "\t" + t.y; }

thing@ carried(player@ p, const string&in name) {
	for (uint i = 0; i < things.length(); i++) {
		if (things[i].owner == p.key && things[i].name == name) return things[i];
	}
	inform(p, "You don't have that.");
	return null;
}

int count_carried(player@ p) {
	int count = 0;
	for (uint i = 0; i < things.length(); i++) {
		if (things[i].owner == p.key) count++;
	}
	return count;
}

void take(player@ p) {
	for (uint i = 0; i < things.length(); i++) {
		thing@ t = things[i];
		if (!t.owner.empty() || distance(p.x, p.y, t.x, t.y) > 1) continue;
		if (count_carried(p) >= 3) {
			inform(p, "Your hands are full.");
			return;
		}
		t.owner = p.key;
		things_dirty = true;
		for (uint n = 0; n < players.length(); n++) {
			if (players[n].joined) send(players[n], "taken\t" + t.id);
		}
		send(p, "have\t" + t.name);
		return;
	}
	inform(p, "There is nothing here to take.");
}

void drop(player@ p, const string&in name) {
	thing@ t = carried(p, name);
	if (@t == null) return;
	t.owner = "";
	t.x = p.x;
	t.y = p.y;
	things_dirty = true;
	send(p, "lost\t" + t.name);
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined) send(players[i], thing_message(t));
	}
}

void give(player@ p, const string&in receiver, const string&in name) {
	thing@ t = carried(p, name);
	if (@t == null) return;
	player@ other = find_player(receiver);
	if (@other == null || @other == @p || distance(p.x, p.y, other.x, other.y) > 2) inform(p, "They aren't close enough.");
	else if (count_carried(other) >= 3) inform(p, other.name + " can't carry more.");
	else {
		t.owner = other.key;
		things_dirty = true;
		send(p, "lost\t" + t.name);
		send(other, "have\t" + t.name);
		inform(other, "From " + p.name + ".");
	}
}

void use(player@ p, const string&in name) {
	thing@ t = carried(p, name);
	if (@t == null) return;
	if (!p.chat.take()) inform(p, "Not so fast, please."); // Noise is limited like talking.
	else if (t.name == "bell" || t.name == "harmonica") send_near(p.x, p.y, 25, "noise\t" + t.name + "\t" + p.x + "\t" + p.y + "\t" + p.name);
	else inform(p, "Nothing happens.");
}

// Moderation.
void report(player@ p, const string&in name, const string&in text) {
	if (!p.chat.take(2)) {
		inform(p, "Please wait a little.");
		return;
	}
	string line = "REPORT from " + p.name + " about " + name.substr(0, 16).escape() + ": " + text;
	log_moderation(line);
	int told = 0;
	for (uint i = 0; i < players.length(); i++) {
		if (!players[i].joined || rank(players[i].key) == 0) continue;
		inform(players[i], line);
		told++;
	}
	inform(p, told > 0 ? "Thank you. A moderator has been told." : "Thank you. A moderator will read this later.");
}

void moderate(player@ p, const string&in action, const string&in name, const string&in amount, const string&in reason) {
	if (rank(p.key) == 0) {
		inform(p, "The server doesn't know this command.");
		return;
	}
	string key = name.lower();
	if (!regexp_match(key, "^[a-z][a-z0-9]{1,15}$") || !regexp_match(amount, "^[0-9]{1,5}$") || reason.empty()) {
		inform(p, "A name, a number and a reason are needed.");
		return;
	}
	if (rank(key) >= rank(p.key)) {
		inform(p, "You can't do that to them.");
		return;
	}
	player@ target = find_player(key);
	int64 number = parse_int(amount);
	if ((action == "warn" || action == "kick") && @target == null) {
		inform(p, "They aren't here.");
		return;
	}
	if (action == "warn") inform(target, "A warning from the moderators: " + reason);
	else if (action == "kick") disconnect(target, "You have been sent away. Reason: " + reason);
	else if (action == "mute" || action == "ban") {
		if (!file_exists("data/accounts/p_" + key + ".json")) {
			inform(p, "There is no such account.");
			return;
		}
		player@ changed = target;
		int64 banned_until = 0;
		string old_reason;
		if (@changed == null) { // Not here at the moment, so change the file.
			@changed = player(0, "");
			changed.name = key;
			if (!load_player(changed, banned_until, old_reason)) {
				inform(p, "The player can't be loaded.");
				return;
			}
		}
		if (action == "mute") { // In minutes. 0 ends it.
			changed.muted_until = now() + number * 60;
			if (@target != null) inform(target, number > 0 ? "You can't talk for " + number + " minutes. Reason: " + reason : "You can talk again.");
			save_player(changed, banned_until, old_reason);
		} else { // In days. 0 ends it.
			if (@target != null) disconnect(target, "You are banned for " + number + " days. Reason: " + reason);
			save_player(changed, now() + number * 86400, reason);
		}
	} else {
		inform(p, "The actions are warn, kick, mute and ban.");
		return;
	}
	log_moderation(p.name + ": " + action + " " + key + " " + number + ", " + reason);
	inform(p, "Done: " + action + " " + key + ".");
}

// Saving.
string player_file(const string&in key) { return "data/players/p_" + key + ".json"; }

bool save_file(const string&in name, const string&in text) {
	if (!file_put_contents(name + ".new", text)) {
		log("CAN'T WRITE " + name);
		return false;
	}
	file_delete(name);
	return file_move(name + ".new", name);
}

// Returns an empty string if there is no such file.
string load_file(const string&in name) {
	if (!file_exists(name) && file_exists(name + ".new")) file_move(name + ".new", name);
	return file_exists(name) ? file_get_contents(name) : "";
}

bool save_player(player@ p, int64 banned_until = 0, const string&in ban_reason = "") {
	json_object o = {{"x", p.x}, {"y", p.y}, {"muted_until", p.muted_until}, {"banned_until", banned_until}, {"ban_reason", ban_reason}};
	json_array ignored;
	for (uint i = 0; i < p.ignored.length(); i++) ignored.add(p.ignored[i]);
	o["ignored"] = ignored;
	p.dirty = !save_file(player_file(p.key), o.stringify());
	return !p.dirty;
}

// Returns false if there is a file that can't be read. A new player is no error.
bool load_player(player@ p, int64&out banned_until, string&out ban_reason) {
	banned_until = 0;
	ban_reason = "";
	string text = load_file(player_file(p.key));
	if (text.empty() && !file_exists(player_file(p.key))) return true;
	try {
		json_object@ o = parse_json(text);
		p.x = o["x"];
		p.y = o["y"];
		p.muted_until = o.get("muted_until", 0);
		banned_until = o.get("banned_until", 0);
		ban_reason = string(o.get("ban_reason", ""));
		read_names(o.get_array("ignored"), p.ignored);
		return true;
	} catch {
		log("DAMAGED FILE " + player_file(p.key) + ": " + get_exception_info());
	}
	return false;
}

void load_things() {
	string text = load_file("data/things.json");
	if (text.empty()) {
		things = {thing("1", "lantern", 19, 5), thing("2", "bell", 20, 15), thing("3", "harmonica", 5, 14), thing("4", "rope", 12, 24)};
		things_dirty = true;
		return;
	}
	json_array@ list = parse_json(text); // If this file is damaged, the server must not start and replace it.
	for (uint i = 0; i < list.length(); i++) {
		json_object@ o = list.get_object(i);
		thing t(o["id"], o["name"], o["x"], o["y"]);
		t.owner = string(o["owner"]);
		things.insert_last(t);
	}
}

void save_everything() {
	for (uint i = 0; i < players.length(); i++) {
		if (players[i].joined && players[i].dirty) save_player(players[i]);
	}
	if (!things_dirty) return;
	json_array list;
	for (uint i = 0; i < things.length(); i++) {
		thing@ t = things[i];
		json_object o = {{"id", t.id}, {"name", t.name}, {"x", t.x}, {"y", t.y}, {"owner", t.owner}};
		list.add(o);
	}
	things_dirty = !save_file("data/things.json", list.stringify());
}

void write_status() {
	json_object o = {{"players", count_joined()}, {"time", now()}};
	save_file("data/status.json", o.stringify());
}

// Time and logs.
int64 now() { return int64(timestamp()) / 1000000; } // Seconds since 1970.
string date(int64 seconds) { return timestamp(seconds * 1000000).format("%Y-%m-%d %H:%M") + " UTC"; }

void write_log(const string&in kind, const string&in text) {
	string line = timestamp().format("%Y-%m-%d %H:%M:%S") + " " + text;
	directory_create("logs");
	file_put_contents("logs/" + kind + "-" + line.substr(0, 10) + ".log", line + "\n", true);
}
void log(const string&in text) {
	println(text);
	write_log("world", text);
}
void log_chat(const string&in text) { write_log("chat", text); }
void log_moderation(const string&in text) {
	log(text);
	write_log("moderation", text);
}

// Logs of players are personal data. Don't keep them longer than you need them.
void delete_old_logs() {
	string oldest = (timestamp() - timespan(30, 0, 0, 0, 0)).format("%Y-%m-%d");
	string[]@ files = find_files("logs/*.log");
	for (uint i = 0; i < files.length(); i++) {
		string day = files[i].substr(files[i].length() - 14, 10);
		if (!files[i].starts_with("moderation") && day < oldest) file_delete("logs/" + files[i]);
	}
}
```

Start the office and the world in two terminals. The world says that the harbor is open, and then nothing happens, because nobody is there yet.

### The language of the harbor
Each message is one line of text. Its fields are separated by tabs, and the first one says what it is about. These are the messages from the game to the world:

* `join`, version of the protocol, ticket.
* `walk` and one of the letters n, e, s and w.
* `say` and `shout` with a text, `tell` with a name and a text.
* `take`, `drop` and a thing, `give` with a name and a thing, `use` and a thing.
* `who`, `ignore` and a name, `report` with a name and a reason.
* `mod` with an action, a name, a number and a reason.

The answers follow the same pattern. `step`, for example, contains the id of the walker, the new place and the kind of ground.

Everything travels reliably on a single channel. For a world in which people take five steps per second, that is right, and it has a great advantage: messages arrive in the order in which they were sent. Nobody can take a step before they have come near. If you build something fast, such as a race, positions deserve an unreliable channel of their own, as the tutorial explains.

### From a connection to a player
A new connection is only a peer. It has ten seconds to show a ticket. `begin_login` sends the ticket to the office with the `http` class, which works in the background, and `check_logins` looks in each turn of the loop whether an answer is there. The world never stands still for it.

`join_game` then loads the file of the player and answers four questions. Is the same player here already? Is the file readable? Is the player banned? Is there room?

The first question is more important than it seems. When a wireless connection breaks, the server only notices after 10 to 35 seconds. A player who comes back at once would meet themselves. The old connection is ended, and its data is saved, before the file is loaded for the new one. The other way round, the new connection would begin with old data, and would lose whatever had happened since the last save.

### Who hears whom
Sending each step to everybody would be simple, and wrong. With a hundred players, each step would become a hundred messages, and a modified client could tell its owner where everybody is.

So each player has a list called `seen`, with those who are near. After each step, `update_sight` compares the distances with the lists. Whoever comes within 12 steps is introduced with a `near` message, whoever leaves this range is taken away with `away`. Steps go only to those who have the walker in their list.

Speech works by distance as well: 10 steps for talking, 40 for shouting. This makes a place out of the map. Friends can stand together on the beach, and what they say stays there.

### Walking speed
One step takes 200 milliseconds. A client that asks sooner is told where it really is, and nothing else happens.

Messages don't arrive at regular intervals, though. If one is delayed by 50 milliseconds and the next one isn't, they arrive closer together than they were sent. A strict check would refuse honest steps. This is why `next_step` is calculated from the time when the step was allowed, and not from the time when it came, as long as the difference is at most 100 milliseconds. On average, nobody is faster than five steps per second.

### Things
A thing either lies somewhere or belongs to somebody. It can't do both, because there is only one variable for it, `owner`. That sounds trivial, but many online games have had the mistake that players could double their gold. It appears where the same fact is stored in two places, for example in the bag of the player and in a list of the world, and one of them is saved before a crash and the other isn't. Here all things are in one file.

For the same reason, what a player carries isn't part of the player's file.

### Errors must not end the world
`handle_message` is called inside a try block. If somebody finds a message that makes your code throw an exception, one player is disconnected, the log tells you what happened, and everybody else walks on. Without this block, a single forgotten check would let any player switch off the server.

There is also a try block around everything in `main`. It saves what can be saved and ends the program with exit code 1, which tells the system to start it again.

### Saving
Every 15 seconds the world saves the players who have changed something, and the things if one of them was moved. A player who leaves is saved at once. In the worst case a crash costs a quarter of a minute.

Saving is done in the loop, so it makes the loop wait. A small file takes less than a millisecond on a normal disk. If you store much more for each player, save only a few of them in each turn.

## Step 5: Moderation
As soon as strangers meet, somebody will spoil it for the others. Whoever runs a place on the internet needs tools for that before the first evening on which they are needed. The harbor has three layers.

**What everybody can do for themselves.** `ignore` makes a person silent for one player. Nobody has to be asked, it works at once, and it lasts, because it is saved. The ignored person gets no hint. It solves most conflicts.

**What everybody can report.** `report` goes to all moderators who are online and into a file for the others. A report that disappears is worse than none, so the answer says honestly whether somebody has been told or will read it later.

**What moderators can do.** The four actions have different weights. A warning is a sentence. A kick ends the connection, and the player can come back at once. A mute takes away the voice for some minutes, but not the game. A ban lasts for days. Each one needs a reason, which the player hears, and each one is written into the moderation log together with the name of the moderator. If two moderators remember an evening differently, the log helps.

Look at the details of `moderate`:

* The rank is checked on the server. The client of a moderator offers more commands, but that is only politeness.
* A player who tries it hears the same answer as for any unknown command.
* Nobody can act against somebody of the same or a higher rank. Otherwise the first quarrel between two moderators would be a duel.
* Mutes and bans also work for people who aren't online. Then the file is changed.
* 0 minutes or 0 days end the punishment.

A ban affects an account, and making a new account takes a minute. A ban by address would affect everybody in the same house, or even everybody of the same phone company, and the person concerned gets another address tomorrow. There is no perfect answer. The limit of five new accounts per hour and address slows people down, and a person who notices that it isn't worth the trouble usually leaves.

Write down your rules in a few sentences, and show them when an account is created. It is much easier to act on a rule that was known.

## Step 6: A test that plays the game
You could test the harbor by starting two clients, walking about and listening. You would do it carefully the first time, quickly the third time, and not at all before the small change on a Sunday evening that breaks everything.

This program does it for you in less than a minute. It behaves like several clients at once, sends messages and checks the answers.

```nvgt
// harbor_test.nvgt: plays through the rules of the harbor without a window.
#pragma console
int office_port, world_port, checks = 0, failures = 0;

void check(bool good, const string&in what) {
	checks++;
	if (good) return;
	failures++;
	println("FAILED: " + what);
}

// Sends a form to the office and returns the status.
int post(const string&in path, const string&in body, string&out answer, const string&in secret = "") {
	http h;
	h.max_retries = 1;
	h.post("http://127.0.0.1:" + office_port + path, body, {{"X-Harbor-Secret", secret}, {"Content-Type", "application/x-www-form-urlencoded"}});
	h.wait();
	answer = h.response_body;
	return h.status_code;
}

string ticket(const string&in name, const string&in password) {
	string answer;
	return post("/login", "name=" + name + "&password=" + password, answer) == 200 ? answer : "";
}

bot@[] bots;
class bot {
	network net;
	uint64 server = 0;
	string[] inbox;
	bool online = false;
	bot() {
		bots.insert_last(this);
		net.setup_client(1, 1);
		server = net.connect("127.0.0.1", world_port);
		timer t;
		while (!online && t.elapsed < 3000) update_all();
	}
	void send(const string&in message) { net.send_reliable(server, message, 0); }
	void update() {
		if (server == 0) return;
		const network_event@ e = net.request();
		while (e.type != event_none) {
			if (e.type == event_connect) online = true;
			else if (e.type == event_receive) inbox.insert_last(e.message);
			else online = false;
			@e = net.request();
		}
	}
	void leave() { net.disconnect_peer_softly(server); }
	// Waits for a message that begins like this and returns it. Earlier ones are dropped.
	string expect(const string&in beginning, int time = 2000) {
		timer t;
		do {
			while (!inbox.empty()) {
				string message = inbox[0];
				inbox.remove_at(0);
				if (message.starts_with(beginning)) return message;
			}
			update_all();
		} while (t.elapsed < time);
		return "";
	}
	bool gets(const string&in beginning, int time = 2000) { return !expect(beginning, time).empty(); }
	bool join(const string&in name, const string&in password) {
		send("join\t1\t" + ticket(name, password));
		return gets("welcome");
	}
	// Returns how many of the steps were done.
	int walk(const string&in directions, int pause = 210) {
		int done = 0;
		for (uint i = 0; i < directions.length(); i++) {
			send("walk\t" + directions[i]);
			timer t;
			while (t.elapsed < pause) update_all();
		}
		pump(200);
		for (int i = int(inbox.length()) - 1; i >= 0; i--) {
			if (!inbox[i].starts_with("step\t" + id + "\t")) continue;
			done++;
			inbox.remove_at(i);
		}
		return done;
	}
	string id;
}

void update_all() {
	for (uint i = 0; i < bots.length(); i++) bots[i].update();
	wait(2);
}
void pump(int time) {
	timer t;
	while (t.elapsed < time) update_all();
}
bot@ enter(const string&in name, const string&in password) {
	bot b;
	b.send("join\t1\t" + ticket(name, password));
	string welcome = b.expect("welcome");
	check(!welcome.empty(), name + " can't join");
	if (!welcome.empty()) b.id = welcome.split("\t")[1];
	pump(100);
	return b;
}

void main() {
	json_object@ config = parse_json(file_get_contents("harbor.json"));
	office_port = config["office_port"];
	world_port = config["world_port"];
	if (file_exists("data/test_part_two")) after_restart();
	else {
		test_office(config["secret"]);
		test_world();
	}
	println(checks + " checks, " + failures + " failed.");
}

void test_office(const string&in secret) {
	string answer;
	check(post("/register", "name=Kim&password=short", answer) == 422, "short password");
	check(post("/register", "name=../x&password=seven+wolves", answer) == 422, "bad name");
	check(post("/register", "name=Kim&password=seven+wolves", answer) == 201, "register Kim: " + answer);
	check(post("/register", "name=KIM&password=seven+wolves", answer) == 409, "name taken");
	check(post("/register", "name=Alex&password=eight+wolves", answer) == 201, "register Alex");
	check(post("/register", "name=Con&password=nine+wolves", answer) == 201, "a name that Windows reserves");
	check(post("/login", "name=Kim&password=wrong+wolves", answer) == 403, "wrong password");
	check(post("/login", "name=Nobody&password=wrong+wolves", answer) == 403, "unknown name");
	string t = ticket("kim", "seven+wolves");
	check(t.length() == 64, "ticket");
	check(post("/redeem", "ticket=" + t, answer) == 404, "redeem without the secret");
	check(post("/redeem", "ticket=" + t, answer, secret) == 200 && answer == "Kim", "redeem");
	check(post("/redeem", "ticket=" + t, answer, secret) == 403, "redeem twice");
	int refused = 0;
	for (int i = 0; i < 12; i++) {
		if (post("/login", "name=Victim&password=guess" + i, answer) == 429) refused++;
	}
	check(refused == 2, "guessing is limited, refused " + refused);
}

void test_world() {
	// Joining.
	bot stranger;
	stranger.send("say\tHello");
	stranger.send("join\t0\t" + string("a") * 64);
	check(stranger.gets("end\tThis version"), "old version");
	bot thief;
	thief.send("join\t1\t" + string("a") * 64);
	check(thief.gets("end\tThe login has expired"), "false ticket");
	bot@ kim = enter("Kim", "seven+wolves");
	bot@ alex = enter("Alex", "eight+wolves");
	check(kim.gets("near\t" + alex.id + "\tAlex"), "Kim hears Alex come in");
	check(alex.gets("near\t" + kim.id + "\tKim"), "Alex hears that Kim is there");
	// Walking.
	check(alex.walk("nn") == 2, "two steps");
	check(kim.gets("step\t" + alex.id + "\t19\t4\twood"), "Kim hears the steps");
	check(alex.walk("eee") == 2, "the pier is four boards wide");
	check(kim.gets("bump\t" + alex.id), "Kim hears the bump");
	check(alex.walk("nnnnnn", 20) <= 2, "nobody can run");
	alex.inbox.resize(0);
	alex.walk("nnnnnnnnnnnnn");
	check(kim.gets("away\t" + alex.id), "Alex is too far away");
	check(alex.gets("place\t21\t10\tthe square"), "Alex comes to the square");
	// Talking.
	pump(3000);
	kim.inbox.resize(0);
	alex.send("say\tIs somebody here?");
	check(!kim.gets("said", 400), "too far to be heard");
	alex.send("shout\tHello\x01there!");
	check(kim.expect("shouted\tAlex").ends_with("\tHello there!"), "shouting");
	kim.send("tell\talex\tCome back");
	check(alex.gets("told\tKim\tCome back"), "a private message");
	alex.send("ignore\tKim");
	kim.send("tell\tAlex\tHello?");
	check(!alex.gets("told", 400), "ignoring");
	alex.send("ignore\tKim");
	pump(4000);
	alex.inbox.resize(0);
	for (int i = 0; i < 10; i++) alex.send("say\tline " + i);
	pump(500);
	int lines = 0;
	for (uint i = 0; i < alex.inbox.length(); i++) {
		if (alex.inbox[i].starts_with("said")) lines++;
	}
	check(lines >= 4 && lines <= 6, "chat is limited, heard " + lines);
	// Things.
	kim.send("take");
	check(kim.gets("info\tThere is nothing"), "nothing to take");
	kim.walk("nn");
	kim.send("take");
	check(kim.gets("have\tlantern") && alex.gets("taken\t1"), "taking the lantern");
	kim.send("give\tAlex\tlantern");
	check(kim.gets("info\tThey aren't close"), "giving over a distance");
	kim.send("use\tbell");
	check(kim.gets("info\tYou don't have that"), "using what one doesn't have");
	// Moderation.
	alex.send("mod\tkick\tKim\t0\tbecause");
	check(alex.gets("info\tThe server doesn't know"), "players can't kick");
	pump(4500);
	alex.send("report\tKim\tis too nice");
	check(kim.gets("info\tREPORT from Alex about Kim: is too nice"), "a report");
	kim.send("mod\tmute\tAlex\t5\ttoo loud");
	check(alex.gets("info\tYou can't talk for 5"), "muting");
	pump(2000);
	alex.send("say\tBut");
	check(alex.gets("info\tYou can't talk until"), "a muted player");
	kim.send("mod\tmute\talex\t0\tenough");
	check(alex.gets("info\tYou can talk"), "no longer muted");
	kim.send("mod\tban\tCon\t3\ta test");
	check(kim.gets("info\tDone: ban con"), "banning somebody who isn't here");
	bot con;
	con.send("join\t1\t" + ticket("Con", "nine+wolves"));
	check(con.gets("end\tYou are banned until"), "a banned player");
	// Nonsense and errors.
	bot vandal;
	for (int i = 0; i < 30; i++) vandal.send(random_bytes(random(0, 3000)));
	vandal.send("");
	vandal.send("\t\t\t");
	bot flood;
	for (int i = 0; i < 200; i++) flood.send("who");
	check(flood.gets("end\tYour game sends too much"), "a flood");
	kim.send("walk");
	kim.send("walk\tup");
	kim.send("drop\t../x");
	kim.send("who");
	check(kim.gets("info\t2 here: Alex, Kim"), "the server still works");
	bot@[] crowd;
	for (int i = 0; i < 8; i++) crowd.insert_last(bot());
	int turned_away = 0;
	for (int i = 0; i < 8; i++) {
		if (crowd[i].gets("end\tToo many connections", 200)) turned_away++;
	}
	check(turned_away >= 2 && turned_away < 8, "many connections from one address, refused " + turned_away);
	for (int i = 0; i < 8; i++) crowd[i].leave();
	pump(500);
	// Coming back while the old connection is still there.
	bot@ again = enter("Kim", "seven+wolves");
	check(kim.gets("end\tYou have connected from somewhere else"), "the old connection ends");
	check(alex.walk("s") == 1, "one step back");
	file_put_contents("data/test_part_two", "");
	file_put_contents("data/world.stop", "");
	check(again.gets("end\tThe harbor is closing", 4000), "closing");
	check(alex.gets("end\tThe harbor is closing"), "closing for the other one");
	println("Now start the world server again, and then this test.");
}

void after_restart() {
	file_delete("data/test_part_two");
	bot kim;
	kim.send("join\t1\t" + ticket("Kim", "seven+wolves"));
	check(kim.gets("place\t19\t4"), "Kim is back at the same place");
	check(kim.gets("have\tlantern"), "Kim still has the lantern");
	kim.send("drop\tlantern");
	check(kim.gets("thing\t1\tlantern\t19\t4"), "dropping the lantern");
	bot con;
	con.send("join\t1\t" + ticket("Con", "nine+wolves"));
	check(con.gets("end\tYou are banned until"), "a ban lasts");
}
```

To run it, use a copy of the server folder without a data folder, because the test creates accounts. `harbor.json` must contain Kim as an administrator, and `public` should be false.

1. Start the office and the world.
2. Start the test. It says "50 checks, 0 failed." In the end it stops the world.
3. Start the world again, and then the test. This time it only looks whether everything is still as it was, and says "4 checks, 0 failed."

For the next run, begin with an empty data folder again, and restart the office as well, since it remembers the attempts to log in.

### How it works
A `bot` is a client without a window. `expect` waits for a message that begins with a certain text, and `walk` takes several steps at the speed that is allowed.

Notice how many checks are about things that must not happen. Nobody can run. A message in the distance isn't heard. A ticket doesn't work twice. A player can't kick. When you play the game yourself, you never try such things, but others will.

The part with the vandal sends random bytes, and the flood sends 200 messages at once. After that, an ordinary question must still get an ordinary answer.

Whenever you find a mistake in the server, first add a check that fails because of it, and then correct it. After a few months, the test is the most valuable file of the project.

## Step 7: The game
What is left is the program that the players see, or rather hear. It is simple compared with the server, because it decides nothing.

```nvgt
// harbor.nvgt: the game of the player.
const string OFFICE = "http://127.0.0.1:28090"; // https://harbor.example.com when it is online.
const string WORLD_HOST = "127.0.0.1"; // harbor.example.com
const uint16 WORLD_PORT = 28091;
const string PROTOCOL = "1";
const int RATE = 44100;

// Sounds.
sound@[] playing;
dictionary samples; // Prepared noises.

float[]@ make_noise(double seconds, double brightness, double decay) {
	float[] data(int(RATE * seconds));
	double value = 0, loudest = 0.001;
	for (uint i = 0; i < data.length(); i++) {
		double progress = double(i) / data.length();
		value += (random(-1000, 1000) / 1000.0 - value) * brightness;
		data[i] = value * exp(-decay * progress) * (1 - progress);
		if (abs(data[i]) > loudest) loudest = abs(data[i]);
	}
	for (uint i = 0; i < data.length(); i++) data[i] = data[i] * 0.7 / loudest;
	return data;
}

float[]@ make_tone(double frequency, double seconds, double decay) {
	float[] data(int(RATE * seconds));
	for (uint i = 0; i < data.length(); i++) {
		double time = double(i) / RATE;
		data[i] = (sin(time * frequency * 6.28318) + 0.4 * sin(time * frequency * 2.76 * 6.28318)) * 0.5 * exp(-decay * time);
	}
	return data;
}

void make_sounds() {
	samples.set("wood", @make_noise(0.09, 0.12, 5));
	samples.set("stone", @make_noise(0.06, 0.5, 6));
	samples.set("carpet", @make_noise(0.08, 0.03, 4));
	samples.set("metal", @make_tone(620, 0.25, 18));
	samples.set("sand", @make_noise(0.16, 0.7, 2));
	samples.set("bump", @make_noise(0.2, 0.02, 4));
	samples.set("bell", @make_tone(880, 1.5, 3));
	samples.set("harmonica", @make_tone(440, 0.8, 2));
	samples.set("message", @make_tone(1200, 0.12, 25));
}

// Where a sound is, seen from the listener. Pan from -100 to 100, volume from -100 to 0.
void place(int dx, int dy, float&out pan, float&out volume) {
	pan = clamp(dx * 8, -90, 90);
	int far = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
	volume = -far * 1.8;
	if (dy < 0) volume -= 3; // Behind the listener, who always faces north.
}

void play(const string&in name, int x, int y) {
	float[]@ data;
	if (!samples.get(name, @data)) return;
	float pan, volume;
	place(x - my_x, y - my_y, pan, volume);
	sound s;
	if (!s.load_pcm(data, RATE, 1)) return;
	s.pan = pan;
	s.volume = volume;
	s.play();
	playing.insert_last(s);
	for (int i = int(playing.length()) - 1; i >= 0; i--) {
		if (!playing[i].playing) playing.remove_at(i);
	}
}

// What the player knows about the harbor.
class person {
	string name;
	int x, y;
	person(const string&in name, int x, int y) {
		this.name = name;
		this.x = x;
		this.y = y;
	}
}
network net;
uint64 server = 0;
bool connected = false, joined = false;
string my_id, my_name, ending, place_name, place_description;
int my_rank = 0, my_x = 0, my_y = 0;
dictionary people, things; // The keys are the ids.
string[] carried, history;
int history_position = 0;

void speak(const string&in text, bool keep = false) {
	screen_reader_speak(text, !keep);
	if (!keep) return;
	history.insert_last(text);
	if (history.length() > 200) history.remove_at(0);
	history_position = history.length();
}

void main() {
	make_sounds();
	string ticket;
	if (!log_in(ticket)) return;
	show_window("The Harbor");
	speak("Entering the harbor.");
	if (!net.setup_client(1, 1)) {
		alert("The Harbor", "The network can't be used.");
		return;
	}
	server = net.connect(WORLD_HOST, WORLD_PORT);
	timer waiting;
	while (ending.empty()) {
		wait(5);
		update_network(ticket);
		if (!joined && waiting.elapsed > 15000) ending = "The harbor doesn't answer.";
		if (joined) handle_keys();
		if (key_pressed(KEY_ESCAPE)) {
			net.disconnect_peer_softly(server);
			net.request(200);
			return;
		}
	}
	net.destroy();
	alert("The Harbor", ending);
}

// Asks for the name and the password until the office gives a ticket.
bool log_in(string&out ticket) {
	int choice = question("The Harbor", "Do you have an account already? Choose no to create one.", true);
	if (choice != 1 && choice != 2) return false;
	while (true) {
		string name = input_box("The Harbor", "Your name");
		if (name.empty()) return false;
		string password = input_box("The Harbor", "Your password");
		if (password.empty()) return false;
		string form = "name=" + url_encode(name, "&=+#%") + "&password=" + url_encode(password, "&=+#%"), answer;
		if (choice == 2) {
			int status = post(OFFICE + "/register", form, answer);
			alert("The Harbor", status == 0 ? "The office can't be reached." : answer);
			if (status != 201) continue;
			choice = 1;
		}
		int status = post(OFFICE + "/login", form, answer);
		if (status == 200) {
			ticket = answer;
			return true;
		}
		alert("The Harbor", status == 0 ? "The office can't be reached." : answer);
	}
	return false;
}

int post(const string&in address, const string&in form, string&out answer) {
	http h;
	h.max_retries = 1;
	h.connect_timeout = 8000;
	if (h.post(address, form)) h.wait();
	answer = h.response_body;
	return h.status_code;
}

void send(const string&in message) { net.send_reliable(server, message, 0); }

void update_network(const string&in ticket) {
	const network_event@ e = net.request();
	while (e.type != event_none) {
		if (e.type == event_connect) {
			connected = true;
			send("join\t" + PROTOCOL + "\t" + ticket);
		} else if (e.type == event_receive) handle_message(e.message);
		else if (ending.empty()) ending = connected ? "The connection to the harbor was lost." : "The harbor can't be reached.";
		@e = net.request();
	}
}

person@ find_person(const string&in id) {
	person@ p;
	people.get(id, @p);
	return p;
}

void handle_message(const string&in message) {
	string[]@ f = message.split("\t", true, true);
	uint count = f.length();
	if (count < 2) return;
	string type = f[0];
	if (type == "welcome" && count == 4) {
		joined = true;
		my_id = f[1];
		my_name = f[2];
		my_rank = parse_int(f[3]);
		speak("Welcome, " + my_name + ".", true);
	} else if (type == "end") ending = f[1];
	else if (type == "info") {
		play("message", my_x, my_y);
		speak(f[1], true);
	} else if (type == "place" && count == 5) {
		my_x = parse_int(f[1]);
		my_y = parse_int(f[2]);
		if (f[4].empty()) return;
		place_name = f[3];
		place_description = f[4];
		speak(place_name);
	} else if (type == "near" && count == 5) {
		people.set(f[1], @person(f[2], parse_int(f[3]), parse_int(f[4])));
		speak(f[2] + " is near.", true);
	} else if ((type == "away" || type == "gone") && count == 3) {
		people.delete(f[1]);
		speak(f[2] + (type == "away" ? " walks away." : " has left the harbor."), true);
	} else if (type == "step" && count == 5) {
		int x = parse_int(f[2]), y = parse_int(f[3]);
		if (f[1] == my_id) {
			my_x = x;
			my_y = y;
			name_things_here();
		} else {
			person@ p = find_person(f[1]);
			if (@p == null) return;
			p.x = x;
			p.y = y;
		}
		play(f[4], x, y);
	} else if (type == "bump" && count == 4) play("bump", parse_int(f[2]), parse_int(f[3]));
	else if ((type == "said" || type == "shouted") && count == 5) speak(f[1] + (type == "said" ? ": " : " shouts: ") + f[4], true);
	else if (type == "told" && count == 3) {
		play("message", my_x, my_y);
		speak(f[1] + " tells you: " + f[2], true);
	} else if (type == "noise" && count == 5) play(f[1], parse_int(f[2]), parse_int(f[3]));
	else if (type == "thing" && count == 5) things.set(f[1], @person(f[2], parse_int(f[3]), parse_int(f[4])));
	else if (type == "taken") things.delete(f[1]);
	else if (type == "have") {
		carried.insert_last(f[1]);
		speak("You have the " + f[1] + ".", true);
	} else if (type == "lost") {
		int index = carried.find(f[1]);
		if (index >= 0) carried.remove_at(index);
		speak("You no longer have the " + f[1] + ".", true);
	}
}

void name_things_here() {
	string[]@ ids = things.get_keys();
	for (uint i = 0; i < ids.length(); i++) {
		person@ t;
		if (things.get(ids[i], @t) && t.x == my_x && t.y == my_y) speak("A " + t.name + " is here.");
	}
}

// Such as "3 to the right, 2 ahead".
string direction_to(int x, int y) {
	string[] parts;
	if (x != my_x) parts.insert_last(abs(x - my_x) + (x > my_x ? " to the right" : " to the left"));
	if (y != my_y) parts.insert_last(abs(y - my_y) + (y > my_y ? " ahead" : " behind"));
	return parts.empty() ? "right here" : join(parts, ", ");
}

string list_near(dictionary@ list, int range) {
	string[] parts;
	string[]@ ids = list.get_keys();
	for (uint i = 0; i < ids.length(); i++) {
		person@ p;
		list.get(ids[i], @p);
		if (abs(p.x - my_x) <= range && abs(p.y - my_y) <= range) parts.insert_last(p.name + ", " + direction_to(p.x, p.y));
	}
	return parts.empty() ? "Nothing" : join(parts, ". ");
}

string choose_thing() {
	if (carried.empty()) speak("Your hands are empty.");
	if (carried.length() < 2) return carried.empty() ? "" : carried[0];
	string name = input_box("The Harbor", "Which one: " + join(carried, ", ") + "?", carried[0]).trim_whitespace().lower();
	return name;
}

timer since_step;
void handle_keys() {
	string direction;
	if (key_down(KEY_UP)) direction = "n";
	else if (key_down(KEY_DOWN)) direction = "s";
	else if (key_down(KEY_RIGHT)) direction = "e";
	else if (key_down(KEY_LEFT)) direction = "w";
	if (!direction.empty() && since_step.elapsed >= 210) {
		since_step.restart();
		send("walk\t" + direction);
	}
	if (key_pressed(KEY_C)) speak(place_name + ", " + my_x + ", " + my_y);
	if (key_pressed(KEY_L)) speak(place_name + ". " + place_description);
	if (key_pressed(KEY_P)) speak("People near you: " + list_near(people, 12));
	if (key_pressed(KEY_O)) speak("Things near you: " + list_near(things, 12));
	if (key_pressed(KEY_I)) speak(carried.empty() ? "Your hands are empty." : "You have: " + join(carried, ", "));
	if (key_pressed(KEY_W)) send("who");
	if (key_pressed(KEY_T)) send("take");
	if (key_pressed(KEY_D)) {
		string name = choose_thing();
		if (!name.empty()) send("drop\t" + name);
	}
	if (key_pressed(KEY_U)) {
		string name = choose_thing();
		if (!name.empty()) send("use\t" + name);
	}
	if (key_pressed(KEY_PAGEUP) && !history.empty()) {
		if (history_position > 0) history_position--;
		speak(history[history_position]);
	}
	if (key_pressed(KEY_PAGEDOWN) && !history.empty()) {
		if (history_position < int(history.length()) - 1) history_position++;
		speak(history[clamp(history_position, 0, int(history.length()) - 1)]);
	}
	if (key_pressed(KEY_RETURN)) {
		string text = input_box("The Harbor", "Say something, or enter a command. /help lists them.").trim_whitespace();
		string message = to_message(text);
		if (!message.empty()) send(message);
	}
}

// Turns what the player has typed into a message for the server.
string to_message(const string&in typed) {
	string text = typed.replace("\t", " ");
	if (text.empty()) return "";
	if (!text.starts_with("/")) return "say\t" + text;
	string[]@ words = text.split(" ");
	string command = words[0].lower();
	uint count = words.length();
	if (command == "/shout" && count > 1) return "shout\t" + rest(words, 1);
	if (command == "/tell" && count > 2) return "tell\t" + words[1] + "\t" + rest(words, 2);
	if (command == "/give" && count == 3) return "give\t" + words[1] + "\t" + words[2].lower();
	if (command == "/ignore" && count == 2) return "ignore\t" + words[1];
	if (command == "/report" && count > 2) return "report\t" + words[1] + "\t" + rest(words, 2);
	if (my_rank > 0) {
		if ((command == "/warn" || command == "/kick") && count > 2) return "mod\t" + command.substr(1) + "\t" + words[1] + "\t0\t" + rest(words, 2);
		if ((command == "/mute" || command == "/ban") && count > 3) return "mod\t" + command.substr(1) + "\t" + words[1] + "\t" + words[2] + "\t" + rest(words, 3);
	}
	speak("/shout text. /tell name text. /give name thing. /ignore name. /report name reason." + (my_rank > 0 ? " /warn name reason. /kick name reason. /mute name minutes reason. /ban name days reason." : ""), true);
	return "";
}

string rest(string[]@ words, uint first) {
	string result;
	for (uint i = first; i < words.length(); i++) result += (i > first ? " " : "") + words[i];
	return result;
}
```

Start both servers and then the game. Create an account, and you are on the pier. To meet somebody, start the game a second time with another account.

### Keys
* Arrow keys: walk. North is always ahead.
* C: where am I? L: describe this place.
* P: people near me. O: things near me. W: who is online?
* T: take. D: drop. U: use. I: what do I carry?
* Enter: say something, or enter a command that begins with a slash.
* Page up and page down: go through the last messages.
* Escape: leave.

### What to notice
**Your own steps come from the server too.** The game plays a step only when the server has confirmed it. That costs the time that a message takes to the server and back, usually less than a tenth of a second. In return, what you hear is always true. For a faster game you would play your own step at once and correct it if the server disagrees.

**Every sound has a meaning.** The ground tells you where somebody is, even without coordinates: wood means the pier. The pan gives the direction, the volume the distance, and what is behind you is a little quieter. A bell in the tavern can be found by ear.

**Speech is a scarce resource.** Coordinates and names of places interrupt what is being spoken, because they are answers to a key. Messages from others wait for their turn. And as nobody catches everything when three people talk at once, page up brings back the last 200 messages. In a game with chat, this function is as important as the chat.

**Input boxes stop the loop.** While one is open, the game doesn't call `request()`. The connection survives that, since the `network` class keeps it alive by itself, and all messages are handled afterwards. But nothing is heard while typing. If you want to change this, use an input field of your own in the game window. The page about menus and forms shows how.

**The password is visible while it is being typed.** `input_box` can't hide it. The same page has forms with a protected field.

## Running it for months
A program that works for an hour can still fail after three weeks. These are the usual reasons, and what the harbor does about them.

### Memory
Look at every list and every dictionary, and ask what makes it smaller again. Players are removed when they disconnect. Tickets are forgotten after a minute. The counters of the limits are emptied when their time is over. The lists of ignored names have a limit of 100. There is nothing else that grows with time.

### The disk
Logs grow every day. The harbor writes a new file for each day, and deletes files older than 30 days. The moderation log is kept, since a ban may be questioned months later.

If the disk is full nevertheless, `save_file` notices it. The old file is still complete in that case, because the new one is written first. The log can't be written either then, which is why the message also goes to the console. Check the free space from time to time.

### Private data
The chat log contains what people have said to those around them. Private messages aren't logged, only talking and shouting. Tell your players that there is a log, why it exists, and when it is deleted. In many countries you must. And don't keep what you don't need: a file that doesn't exist can't be stolen.

### Is it still alive?
Three things watch over the harbor:

* The system restarts it after an error, see the next section.
* The watchdog restarts it if it hangs. The world reports to the system every ten seconds that its loop is still running.
* The page `/status` tells the world outside. If the time in the status file is older than 30 seconds, the office says that the harbor is closed and answers with status 503. There are free services that look at such a page every few minutes and write you a mail when it fails.

### Updates
Sooner or later the language of the harbor changes. An old game that talks to a new server must not fail in strange ways, so the first message contains the version of the protocol, and a wrong one gets a clear answer: please download the current one. Change `PROTOCOL` in both programs whenever one of them would no longer understand the other.

You need not change it when you add something. An old game ignores messages that it doesn't know, and that is on purpose.

Data changes as well. If players get a new property, old files don't have it. `load_player` uses `get` with a default value for everything that might be missing. Never rename a field in the files without a function that converts the old ones.

For an update of the server, announce it, stop the world, copy the data folder, replace the program, start it, and log in yourself. Keep the old program. If something is wrong, going back takes a minute.

## Going online
### What you need
A small rented Linux server is enough. The harbor needs little: hardly any processor time, and some megabytes of memory apart from the 19 that each check of a password takes for a moment. You also need a name for it, such as harbor.example.com, that points to its address.

The following instructions are for a Linux system with systemd, such as Debian or Ubuntu. Replace the name in all of them by your own.

### Compiling
You can compile for Linux on Windows:

```
nvgt -c -p linux harbor_office.nvgt
nvgt -c -p linux harbor_world.nvgt
```

The world uses the systemd_notify plugin, so its package contains a lib folder. Copy that folder too. Unpack both on the server into `/srv/harbor`, together with `harbor.json`. Now set `public` to true there, and use a new secret.

Give the harbor a user of its own that can do nothing else, and don't run it as root. If somebody ever finds a hole in it, they are in a small room and not in the whole house:

```
sudo useradd --system --home /srv/harbor --shell /usr/sbin/nologin harbor
sudo chown -R harbor:harbor /srv/harbor
sudo chmod 700 /srv/harbor
sudo chmod 600 /srv/harbor/harbor.json
```

### The services
systemd starts programs when the computer starts, and again when they fail. This is `/etc/systemd/system/harbor-world.service`:

```
[Unit]
Description=The world of the harbor
After=network-online.target harbor-office.service
Wants=network-online.target

[Service]
Type=notify
User=harbor
WorkingDirectory=/srv/harbor
ExecStart=/srv/harbor/harbor_world
ExecStop=/bin/sh -c 'touch data/world.stop; while kill -0 "$MAINPID" 2>/dev/null; do sleep 0.2; done'
TimeoutStopSec=20
Restart=on-failure
RestartSec=3
WatchdogSec=60
NoNewPrivileges=true
ProtectSystem=strict
ReadWritePaths=/srv/harbor

[Install]
WantedBy=multi-user.target
```

ExecStop is the important line. Without it, systemd would simply end the program, and up to 15 seconds of the game would be lost. This way it creates the stop file and waits until the world has said goodbye to everybody and saved.

The file for the office, `harbor-office.service`, is the same with these differences: another description, no `harbor-office.service` in the After line, `Type=simple`, no WatchdogSec, `harbor_office` in ExecStart and `data/office.stop` in ExecStop.

Then start both, and look at what they say:

```
sudo systemctl daemon-reload
sudo systemctl enable --now harbor-office harbor-world
systemctl status harbor-world
journalctl -u harbor-world -f
```

### Encryption for the office
The office listens on 127.0.0.1 only. A web server in front of it takes the encrypted connections. An http_server can also do this alone if you give it a tls_certificate, but then you have to get and renew the certificate yourself. Caddy is a good choice, because it does both by itself, and it can keep some paths away from the internet. This is the whole `/etc/caddy/Caddyfile`:

```
harbor.example.com {
	@public path /register /login /status
	handle @public {
		reverse_proxy 127.0.0.1:28090
	}
	handle {
		respond 404
	}
}
```

Only three of the four paths are passed on. `/redeem` is protected by the secret, but a door that doesn't exist is better than one that is locked.

Now change the first lines of the game: `OFFICE` becomes `https://harbor.example.com`, and `WORLD_HOST` becomes `harbor.example.com`.

### The firewall
Three ports must be open: 28091 for UDP, which is the world, and 80 and 443 for TCP, which are for Caddy. 28090 must stay closed. With ufw:

```
sudo ufw allow OpenSSH
sudo ufw allow 28091/udp
sudo ufw allow 80,443/tcp
sudo ufw enable
```

Don't forget the first line, or you lock yourself out. Many providers have a second firewall on their website, which needs the same settings.

The usual mistake here is to open the port of the world for TCP. Then logging in works, but the game says that the harbor can't be reached.

### Backups
A backup on the same disk is no backup. Let another computer, for example one at home, fetch the data every night:

```
rsync -a --delete-after root@harbor.example.com:/srv/harbor/data/ harbor-backup/today/
```

Keep several days, so that you can also go back to the time before a mistake that you only notice on Thursday. Since every file is replaced as a whole, you can copy them while the harbor is running. In the worst case, the copy contains a player from before a step and one from after it.

The backup contains names and password hashes, so protect it like the server. And try it once: take the backup, start the harbor with it on your own computer, and log in. A backup that nobody has ever restored is only a hope.

### Before you invite others
* Run the test with the compiled programs.
* Play from another network, for example with the connection of your phone.
* Pull out the network cable while playing, and come back.
* Restart the whole server, and see whether the harbor is there again without your help.
* Stop the world with `sudo systemctl stop harbor-world`, and look whether the log ends with "The harbor is closing".
* Ask a friend to break it.

## Ideas for going on
Each of these teaches something new. Add the checks to the test first.

1. **A new area.** Build a cellar below the tavern. What must the map know about stairs? Perhaps an area gets a third coordinate, or perhaps a rectangle is enough that sends you somewhere else.
2. **Changing the password.** The office needs a new path. Ask for the old password too, and think about the limits.
3. **A harmonica that plays notes.** Let the number keys play while it is in the hand. The message `noise` needs one more field, and the limit must allow a melody.
4. **Friends.** Tell a player when a friend comes in. Must the friend agree? What does somebody learn who adds a stranger?
5. **A lantern that matters.** Let it be dark at night, so that descriptions are only spoken to those who carry the lantern or stand beside it. The server has to decide that, not the client.
6. **A shared goal.** Hide a treasure on the beach that needs the rope and two people at once. This is the moment when the harbor becomes a game.
7. **Fishing with a score.** Keep the best catches with the ideas of the networking cookbook, and show them on a web page.

The networking cookbook has more building blocks, such as web sockets, mails from the server and a client that connects again by itself. The class `server_link` from there would suit the harbor well. But remember that a ticket is only valid once, so the client needs a new one from the office each time.
