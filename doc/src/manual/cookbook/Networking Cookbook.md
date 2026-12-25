# Networking Cookbook
This page contains short, complete programs for common network tasks: downloading files, talking to web services, keeping a table of scores on a server, checking for updates, web sockets, TCP and UDP, mail, and the checks that every server needs. Each recipe says what it is for, gives a program that works as it is, and then explains the parts that are easy to get wrong.

You can read the recipes in any order. They assume that you can write a game loop and a class. For a multiplayer game built with the `network` class, read the networking and multiplayer tutorial first. The project The Harbor, in the section about practical projects, puts many of the ideas on this page together in one program.

Most programs here write to the console with `println`, so that nothing distracts from the network code. In a game, put your own sounds and speech in those places. Run them from a terminal, for example with `nvgt download.nvgt`.

## Before you begin
### Which class for what
* A web page, a file on a web server or a web service: `http`.
* Answering web requests yourself: `http_server`.
* A connection to a web service that stays open: `web_socket`.
* Players of your own game who play together: `network`.
* Another program that speaks its own protocol over TCP or UDP: `stream_socket`, `server_socket` and `datagram_socket`.

### Three rules for everything on this page
**Never wait in the game loop.** An answer from the other side of the world takes a tenth of a second on a good day and half a minute on a bad one. During that time the game must still play its sounds and react to keys. So a request is started, and then the loop looks now and then whether it has finished.

**Expect failure.** Networks fail all the time, on trains, in hotels, when a server is restarted. Every program that uses the network needs an answer to the question what happens now. Usually this is a short message, and a game that simply goes on.

**Don't trust what arrives.** A server must check everything that a client sends, because anybody can write a client. A client should also check what a server sends, because a mistake on the server shouldn't end the game with an error message.

### A practice server
Experiments are easier with a server that you control. This one runs on your own computer, answers the addresses that the following recipes use, and is slow or fails on purpose where that is useful. Save it as `practice_server.nvgt`, start it in a terminal of its own, and leave it running. Press Ctrl+C to end it.

```nvgt
// practice_server.nvgt
#pragma console
const uint16 PORT = 28080;
int flaky_count = 0;

void main() {
	http_server server;
	if (!server.start(socket_address("127.0.0.1", PORT))) {
		println("Port " + PORT + " is in use. Is the practice server running already?");
		return;
	}
	// The contents of a file to download, about 3 megabytes.
	string big = string("All work and no play makes a dull game. ") * 80000;
	http_server_request@[] slow;
	uint64[] slow_since;
	println("The practice server is running on http://127.0.0.1:" + PORT);
	while (true) {
		http_server_request@ r = server.get_request(20 * MILLISECONDS);
		// Requests to /slow are answered after 5 seconds, without holding up the others.
		while (slow.length() > 0 && ticks() - slow_since[0] >= 5000) {
			slow[0].respond("Sorry for the delay.");
			slow.remove_at(0);
			slow_since.remove_at(0);
		}
		if (@r == null) continue;
		println(r.method + " " + r.uri);
		if (r.path == "/hello") r.respond("Hello from the practice server!");
		else if (r.path == "/big.bin") {
			r.set_header("X-SHA256", string_hash_sha256(big));
			r.respond(big, 200, "application/octet-stream");
		} else if (r.path == "/weather") send_weather(r);
		else if (r.path == "/slow") {
			slow.insert_last(r);
			slow_since.insert_last(ticks());
		} else if (r.path == "/flaky") {
			// Two of three requests fail.
			flaky_count++;
			if (flaky_count % 3 != 0) r.respond("Try again later.", 503);
			else r.respond("It worked this time.");
		} else if (r.path == "/news") send_news(r);
		else if (r.path == "/notes" && r.method == "POST") receive_note(r);
		else if (r.path == "/update.json" && file_exists("update.json")) r.respond(file_get_contents("update.json"), 200, "application/json");
		else r.respond("There is nothing here.", 404);
	}
}

void send_weather(http_server_request@ r) {
	string town = r.get_parameter("town");
	if (town.empty()) {
		r.respond("""{"error": "Please give a town."}""", 400, "application/json");
		return;
	}
	json_object answer = {{"town", town}, {"temperature", 17.5}};
	json_array days = {"rain", "fog", "sun"};
	answer["days"] = days;
	r.respond(answer.stringify(), 200, "application/json");
}

void send_news(http_server_request@ r) {
	string text = "The new map is ready.\nThe wolves are a little less hungry.";
	string tag = "\"" + string_hash_md5(text) + "\"";
	r.set_header("ETag", tag);
	if (r.get_header("If-None-Match") == tag) r.respond("", 304);
	else r.respond(text);
}

void receive_note(http_server_request@ r) {
	if (r.get_header("Authorization") != "Bearer practice-token") {
		r.respond("""{"error": "Who are you?"}""", 401, "application/json");
		return;
	}
	try {
		json_object@ note = parse_json(r.body);
		string text = note["text"];
		json_object answer = {{"length", text.length()}};
		r.respond(answer.stringify(), 201, "application/json");
	} catch {
		r.respond("""{"error": "That isn't a note."}""", 400, "application/json");
	}
}
```

It listens on 127.0.0.1, so only programs on the same computer can reach it, and no firewall asks for permission.

Look at how `/slow` works. The request is put in a list and answered later, while the loop goes on. An `http_server` never forces you to answer at once, and a server that calls `wait(5000)` instead would make every other client wait as well.

## Requests to web servers
### Recipe 1: Fetching text while the game runs
Use this for a message of the day, a list of servers, or anything else that is small enough to keep in a variable.

```nvgt
// Fetches a text in the background.
#pragma console
class web_text {
	string text, error;
	bool finished = false;
	private http request;

	web_text(const string&in address) {
		request.connect_timeout = 10000;
		if (!request.get(address)) {
			error = "The address isn't valid.";
			finished = true;
		}
	}
	// Call this in the game loop. Returns true in the one turn in which the request finishes.
	bool update() {
		if (finished || !request.complete) return false;
		finished = true;
		if (request.status_code == 200) text = request.response_body;
		else if (request.status_code == 0) error = "The server can't be reached.";
		else error = "The server answered " + request.status_code + " " + http_status_reason(http_status(request.status_code)) + ".";
		return true;
	}
}

void main() {
	web_text news("http://127.0.0.1:28080/hello");
	int turns = 0;
	while (!news.finished) {
		wait(5);
		turns++; // The whole game would go on here.
		if (news.update()) println(news.error.empty() ? news.text : "Error: " + news.error);
	}
	println("The game loop ran " + turns + " times meanwhile.");
}
```

`get()` returns at once, and the request runs on a thread of its own. The only thing left to do is to look at `complete` once per frame.

Two mistakes are common. The first is to look only at `complete`: it is also true if the request has failed. The second is to use the body without looking at `status_code`. A page that says "404 Not Found" has a body too, and nobody wants to hear it as the message of the day.

`response_body` gives each piece of the answer only once. Reading it when the request is complete gives everything. If you read it earlier, for example in a condition, keep what you received.

If the player closes the game, there is nothing special to do. When the object is destroyed the request is cancelled.

### Recipe 2: Downloading a large file with progress
A sound pack of 300 megabytes should not be kept in memory, must not leave half a file behind if the connection breaks, and the player wants to know how far it is.

```nvgt
// Downloads a file, reports the progress and checks the result.
#pragma console
class downloader {
	string error;
	bool finished = false;
	int64 received = 0;
	private http request;
	private file output;
	private string target, checksum;
	private uint tries = 1;

	// checksum is the expected SHA-256 of the file in hexadecimal, or empty if it isn't known.
	downloader(const string&in address, const string&in target, const string&in checksum = "") {
		this.target = target;
		this.checksum = checksum;
		request.max_retries = 5; // One for the request, the others for redirects and broken connections.
		if (!request.get(address)) fail("The address isn't valid.");
	}
	~downloader() {
		if (!finished) fail("cancelled");
	}
	// From 0 to 100, or -1 if the server doesn't tell the size.
	int percent {
		get { return request.progress < 0 ? -1 : int(request.progress * 100); }
	}
	void update() {
		if (finished) return;
		bool complete = request.complete; // Ask this first. Whatever arrives after it is read in the next turn.
		if (request.status_code == 200) {
			string data = request.response_body;
			if (!output.active && !output.open(target + ".part", "wb")) {
				fail("The file can't be written.");
				return;
			}
			if (!data.empty() && output.write(data) != data.length()) {
				fail("The disk may be full.");
				return;
			}
			received += data.length();
		}
		if (!complete) return;
		if (request.status_code != 200) {
			fail(request.status_code == 0 ? "The server can't be reached." : "The server answered with status " + request.status_code + ".");
			return;
		}
		int64 expected = request.response_headers.content_length;
		output.close();
		if (expected >= 0 && received != expected) fail("The file did not arrive in one piece.");
		else if (!checksum.empty() && hash_file(target + ".part") != checksum.lower()) fail("The file is damaged.");
		else {
			file_delete(target);
			if (!file_move(target + ".part", target)) fail("The file can't be renamed.");
			else finished = true;
		}
	}
	private void fail(const string&in reason) {
		error = reason;
		finished = true;
		request.reset();
		output.close();
		file_delete(target + ".part");
	}
	private string hash_file(const string&in path) {
		return string_hash_sha256(file_get_contents(path)).lower();
	}
}

void main() {
	downloader d("http://127.0.0.1:28080/big.bin", "big.bin");
	int spoken = -10;
	while (!d.finished) {
		wait(5);
		d.update();
		if (d.percent >= spoken + 10) { // Every ten percent, not every frame.
			spoken = d.percent - d.percent % 10;
			println(spoken + " percent");
		}
	}
	println(d.error.empty() ? "Saved " + d.received + " bytes." : "The download failed: " + d.error);
	file_delete("big.bin"); // This was only an example.
}
```

The data goes into a file whose name ends in `.part`, and only gets its real name when everything is right. If the game is closed in the middle, the next start finds no `big.bin` and begins again, instead of loading half a file.

The order inside `update()` matters. If you read the body first and then asked for `complete`, the last piece could arrive between the two, and would be lost.

A checksum makes sure that the file is the one you uploaded. Publish it in a place that you trust, such as the signed update information of recipe 8, and not only beside the file, because whoever replaces the file could replace the checksum too. `string_hash_sha256` needs the whole file in memory for a moment. That is fine for some hundred megabytes on a computer, but on a phone you may prefer to offer the pack in several files.

Speak the progress when the player asks for it, or every ten percent as here. A screen reader that says a new number several times a second is useless.

If the connection breaks while a file is being received, the http class starts the request again and forgets what it had. This program would then have written the beginning twice, but the size no longer matches, so it says that the file is bad rather than keeping it. If your players often have bad connections, set `max_retries` to 1 and start the download again yourself.

### Recipe 3: Asking a JSON web service
Many web services answer in JSON, for example weather services, or a server of your own that lists the running games.

```nvgt
// Asks a web service a question and reads its answer.
#pragma console
class weather {
	string town;
	double temperature = 0;
	string[] days;
}

// Returns null and sets error if the text isn't what we expect.
weather@ read_weather(const string&in text, string&out error) {
	try {
		json_object@ data = parse_json(text);
		weather w;
		w.town = data["town"];
		w.temperature = data["temperature"];
		json_array@ days = data.get_array("days");
		for (uint i = 0; @days != null && i < days.length() && i < 7; i++) w.days.insert_last(days[i]);
		error = "";
		return w;
	} catch {
		error = "The answer can't be understood: " + get_exception_info();
	}
	return null;
}

void main() {
	spec::uri address("http://127.0.0.1:28080/weather");
	address.add_query_parameter("town", "Saint-Malo & Dinard"); // Encodes the spaces and the ampersand.
	println("Asking " + address);
	http request;
	request.get(address, {{"Accept", "application/json"}});
	while (!request.complete) wait(5); // The game would go on here.
	if (request.status_code != 200) {
		println("No answer, status " + request.status_code);
		return;
	}
	string error;
	weather@ w = read_weather(request.response_body, error);
	if (@w == null) println(error);
	else println("In " + w.town + " it is " + w.temperature + " degrees. Next days: " + join(w.days, ", ") + ".");
}
```

The address is built with `spec::uri` and `add_query_parameter()`. If you glued the name of the town to the address yourself, the ampersand would end the parameter, and the service would only see "Saint-Malo ".

All the reading happens in one function with one try block. `parse_json` throws an exception if the text isn't JSON, which happens more often than one would think, for example when a hotel's login page answers instead of the service. Converting a missing value throws one as well. So either you get a complete `weather` object or null, and the rest of the game never sees half of an answer.

The list of days is limited to 7. A service that suddenly sends a million entries is unlikely, but the limit costs nothing.

### Recipe 4: Sending JSON with an access token
Services that change something usually want to know who you are. The most common way is a token in the Authorization header.

```nvgt
// Sends JSON to a service that needs a token.
#pragma console
void main() {
	json_object note = {{"text", "Remember to feed the wolves."}, {"important", true}};
	name_value_collection headers = {
		{"Content-Type", "application/json"},
		{"Accept", "application/json"},
		{"Authorization", "Bearer practice-token"}
	};
	http request;
	request.max_retries = 1; // Don't store the note twice if the answer gets lost.
	if (!request.post("http://127.0.0.1:28080/notes", note.stringify(), headers)) {
		println("The request could not be started.");
		return;
	}
	while (!request.complete) wait(5);
	string answer = request.response_body;
	if (request.status_code == 201) println("Stored. The service says " + answer);
	else if (request.status_code == 401) println("The token isn't valid.");
	else println("Not stored, status " + request.status_code + ": " + answer);
}
```

Without the Content-Type header, `post()` says that the body is a web form, and many services then refuse it.

`max_retries` deserves a thought every time you send something. By default the http class repeats a request whose connection breaks, up to 10 times. That is what you want when reading. When writing, the server may have received the first request, and only its answer got lost. A repeated "add 100 points" then adds 200.

Use https for anything with a token or a password. Here we only talk to our own computer. And never put a token that is valid for everything into a game that you give away, because it can be read from the game. Give each player a token of their own, as in recipe 21.

### Recipe 5: Timeouts, and trying again politely
When a server is overloaded, thousands of clients that try again at once make sure that it stays so. The usual answer is to wait longer after each failure, and to add a little chance, so that not everybody comes back at the same moment.

```nvgt
// Repeats a request with growing pauses.
#pragma console
class patient_request {
	string text;
	int status = 0;
	bool finished = false;
	int attempts = 0;
	private string address;
	private int max_attempts, longest_wait;
	private http request;
	private bool running = false;
	private timer clock; // Since the attempt began, or since the last one failed.
	private int pause = 0;

	patient_request(const string&in address, int max_attempts = 5, int longest_wait = 10000) {
		this.address = address;
		this.max_attempts = max_attempts;
		this.longest_wait = longest_wait;
		request.connect_timeout = 5000;
		request.max_retries = 3; // Room for redirects.
	}
	void update() {
		if (finished) return;
		if (!running) {
			if (clock.elapsed < pause) return;
			attempts++;
			running = request.get(address);
			if (!running) finished = true; // The address isn't valid, so trying again is pointless.
			clock.restart();
			return;
		}
		bool too_long = clock.elapsed > longest_wait;
		if (!request.complete && !too_long) return;
		running = false;
		status = request.complete ? request.status_code : 0;
		text = request.response_body;
		if (too_long) request.reset(); // Give up on this attempt.
		// No answer at all, too many requests, or a problem of the server. Everything else won't get better by asking again.
		bool worth_repeating = status == 0 || status == 429 || status >= 500;
		if (!worth_repeating || attempts >= max_attempts) {
			finished = true;
			return;
		}
		pause = 500 << (attempts - 1); // 500, 1000, 2000, 4000...
		pause += random(0, pause / 2);
		clock.restart();
		println("Attempt " + attempts + " failed with status " + status + ". Next one in " + pause + " milliseconds.");
	}
}

void main() {
	patient_request p("http://127.0.0.1:28080/flaky");
	while (!p.finished) {
		wait(5);
		p.update();
	}
	println(p.status == 200 ? "After " + p.attempts + " attempts: " + p.text : "Given up with status " + p.status);

	patient_request slow("http://127.0.0.1:28080/slow", 2, 1000);
	while (!slow.finished) {
		wait(5);
		slow.update();
	}
	println("The slow page: " + (slow.status == 200 ? slow.text : "no answer in time"));
}
```

The http class has timeouts of its own, `connect_timeout`, `send_timeout` and `receive_timeout`. They limit how long a single step may stand still, not how long the whole request takes. A server that sends one byte every ten seconds would never exceed them. If the player shouldn't wait longer than ten seconds in all, measure it yourself, as `longest_wait` does here.

Think about which failures deserve another try. A 404 will still be a 404 in a second. A 401 repeated five times may lock the account.

Tell the player what is going on if it takes long, once: "Still trying to reach the server." And let Escape stop it.

### Recipe 6: Many requests, a few at a time
A game with 60 small files to fetch shouldn't fetch them one after the other, since most of the time would be spent waiting. It shouldn't start 60 requests at once either. Four at a time is polite and nearly as fast.

```nvgt
// Works through a list of addresses, a few at a time.
#pragma console
funcdef void queue_callback(const string&in address, int status, const string&in body);

class web_queue {
	uint limit = 4;
	queue_callback@ on_finished;
	private string[] waiting;
	private http@[] running;
	private string[] running_addresses;

	void add(const string&in address) { waiting.insert_last(address); }
	bool idle { get const { return waiting.empty() && running.empty(); } }
	void update() {
		for (int i = int(running.length()) - 1; i >= 0; i--) { // Backwards, because finished ones are removed.
			if (!running[i].complete) continue;
			http@ request = running[i];
			string address = running_addresses[i];
			running.remove_at(i);
			running_addresses.remove_at(i);
			on_finished(address, request.status_code, request.response_body);
		}
		while (running.length() < limit && !waiting.empty()) {
			string address = waiting[0];
			waiting.remove_at(0);
			http request;
			if (!request.get(address)) {
				on_finished(address, 0, "");
				continue;
			}
			running.insert_last(request);
			running_addresses.insert_last(address);
		}
	}
}

int good = 0, bad = 0;
void file_arrived(const string&in address, int status, const string&in body) {
	if (status == 200) good++;
	else {
		bad++;
		println(address + " failed with status " + status);
	}
}

void main() {
	web_queue q;
	@q.on_finished = file_arrived;
	for (int i = 1; i <= 20; i++) q.add("http://127.0.0.1:28080/hello?part=" + i);
	q.add("http://127.0.0.1:28080/missing");
	timer t;
	while (!q.idle) {
		wait(5);
		q.update();
	}
	println(good + " files arrived and " + bad + " failed, in " + t.elapsed + " milliseconds.");
}
```

The answers arrive in any order. If the order matters, keep the address or a number with each answer, as here, rather than counting.

If all requests go to one server and you make them one after the other, set `keepalive` to true on a single `http` object instead. It then uses the same connection again, which saves most of the time with https.

### Recipe 7: Asking whether something has changed
The news of your game change once a week, but each start asks for them. With an ETag, the server answers "nothing new" in a few bytes, and the text comes from the disk.

```nvgt
// Keeps a copy of a page, and only fetches it again if it has changed.
#pragma console
string fetch_with_cache(const string&in address, const string&in cache_file) {
	json_object@ cache;
	try {
		if (file_exists(cache_file)) @cache = parse_json(file_get_contents(cache_file));
	} catch {} // A damaged copy is the same as none.
	name_value_collection headers;
	if (@cache != null && cache.exists("tag") && cache.exists("text")) headers["If-None-Match"] = string(cache["tag"]);
	else @cache = null;
	http request;
	request.get(address, headers);
	while (!request.complete) wait(5);
	if (request.status_code == 304 && @cache != null) {
		println("(nothing new)");
		return cache["text"];
	}
	if (request.status_code == 200) {
		println("(a new version)");
		string text = request.response_body;
		string tag = request["ETag"];
		if (!tag.empty()) {
			json_object fresh = {{"tag", tag}, {"text", text}};
			file_put_contents(cache_file, fresh.stringify());
		}
		return text;
	}
	println("(status " + request.status_code + ")");
	return @cache != null ? string(cache["text"]) : ""; // Old news are better than none.
}

void main() {
	println(fetch_with_cache("http://127.0.0.1:28080/news", "news_cache.json"));
	println(fetch_with_cache("http://127.0.0.1:28080/news", "news_cache.json"));
	file_delete("news_cache.json"); // This was only an example.
}
```

The tag is any text that the server chooses for the current version. The client doesn't need to understand it. Most web servers send ETags for ordinary files by themselves.

A pleasant side effect: without a connection, the game still has the last news.

In a real game, write such a file to the folder that `get_preferences_path()` returns, since the folder of the game may be protected.

### Recipe 8: Checking for updates
Checking for an update has two halves: finding out whether there is one, and making sure that it really comes from you. A game that downloads and starts a file from the internet is a very attractive target.

So the information about the update is signed. You sign it on your own computer with a private key that never leaves it. The game contains the public key, with which it can check signatures but not make them. This is the script for your side:

```nvgt
// sign_update.nvgt: writes update.json, to be uploaded beside the game.
#pragma console
void main() {
	string private_key = file_get_contents("update_private.key");
	if (private_key.length() != 32) {
		private_key = ed25519_generate_private_key();
		file_put_contents("update_private.key", private_key);
		println("A new key was made. Keep update_private.key secret, and make a backup of it.");
	}
	println("Public key for the game: " + string_to_hex(ed25519_get_public_key(private_key)));
	json_object info = {
		{"version", "1.10.0"},
		{"url", "https://example.com/mygame-1.10.0.zip"},
		{"sha256", string_hash_sha256(file_get_contents("mygame-1.10.0.zip"))},
		{"news", "Wolves can now swim."}
	};
	string text = info.stringify();
	json_object signed = {{"info", text}, {"signature", string_to_hex(ed25519_sign(text, private_key))}};
	if (file_put_contents("update.json", signed.stringify())) println("update.json was written.");
}
```

And this is the game's side. Replace PUBLIC_KEY by what the script above has printed.

```nvgt
// Checks whether there is a newer version.
#pragma console
const string VERSION = "1.9.2";
const string PUBLIC_KEY = "0000000000000000000000000000000000000000000000000000000000000000";

// Returns 1 if a is newer than b, -1 if it is older, 0 if they are the same.
int compare_versions(const string&in a, const string&in b) {
	string[]@ x = a.split("."), y = b.split(".");
	for (uint i = 0; i < x.length() || i < y.length(); i++) {
		int64 p = i < x.length() ? parse_int(x[i]) : 0;
		int64 q = i < y.length() ? parse_int(y[i]) : 0;
		if (p != q) return p > q ? 1 : -1;
	}
	return 0;
}

// Returns null if the text wasn't signed by us.
json_object@ read_update(const string&in text) {
	try {
		json_object@ signed = parse_json(text);
		string info = signed["info"];
		string signature = signed["signature"];
		if (!ed25519_verify(info, hex_to_string(signature), hex_to_string(PUBLIC_KEY))) return null;
		return parse_json(info);
	} catch {}
	return null;
}

void main() {
	http request;
	request.get("http://127.0.0.1:28080/update.json");
	while (!request.complete) wait(5); // In a game, do this while the main menu is already open.
	if (request.status_code != 200) return; // No connection is no reason to bother the player.
	json_object@ update = read_update(request.response_body);
	if (@update == null) {
		println("The update information isn't valid.");
		return;
	}
	string version = update["version"];
	if (compare_versions(version, VERSION) > 0) println("Version " + version + " is available. " + string(update["news"]) + "\n" + string(update["url"]));
	else println("This is the newest version.");
}
```

The versions are compared number by number. As text, "1.10.0" comes before "1.9.2", and the game would never find the update.

The version, the address and the checksum are all part of the signed text. If only the file were signed, somebody could offer an old version with a known problem as the newest one.

To download the file, use recipe 2 with the checksum from the update information. To keep things simple you can also just open the download page with `urlopen()`, and let the player do the rest. Whatever you choose, ask before you download anything, and never let a failed check for updates keep somebody from playing.

## A table of scores
### Recipe 9: The score server
This small server receives scores, keeps the best ones in a file and sends them to anybody who asks.

```nvgt
// score_server.nvgt
#pragma console
const uint16 PORT = 28081;
const string DATA_FILE = "scores.json";
const uint TABLE_LENGTH = 100;
const int MAX_SCORE = 1000000;

class entry {
	string name;
	int score = 0;
	entry() {}
	entry(const string&in name, int score) {
		this.name = name;
		this.score = score;
	}
	int opCmp(const entry&in other) { return score - other.score; }
}

entry[] table;
dictionary last_post; // When each address has last sent a score.

void main() {
	if (!load()) return;
	http_server server;
	server.max_body_size = 2000; // Nobody needs more to send a score.
	if (!server.start(socket_address("127.0.0.1", PORT))) {
		println("Port " + PORT + " can't be used.");
		return;
	}
	println("The score server is running with " + table.length() + " scores.");
	timer cleaning;
	while (true) {
		http_server_request@ r = server.get_request(20 * MILLISECONDS);
		if (cleaning.elapsed > 60000) {
			cleaning.restart();
			last_post.delete_all(); // Otherwise it would grow forever.
		}
		if (@r == null) continue;
		if (r.path == "/scores" && r.method == "GET") send_table(r);
		else if (r.path == "/scores" && r.method == "POST") receive_score(r);
		else r.respond("There is nothing here.", 404);
	}
}

void send_table(http_server_request@ r) {
	json_array list;
	for (uint i = 0; i < table.length() && i < 10; i++) {
		json_object o = {{"name", table[i].name}, {"score", table[i].score}};
		list.add(o);
	}
	r.respond(list.stringify(), 200, "application/json");
}

void receive_score(http_server_request@ r) {
	string address = r.client_address.host;
	uint64 last = 0;
	if (last_post.get(address, last) && ticks() - last < 2000) {
		r.respond("Not so fast.", 429);
		return;
	}
	last_post.set(address, ticks());
	string name = r.get_parameter("name").trim_whitespace();
	string score = r.get_parameter("score");
	if (!regexp_match(name, "^[A-Za-z0-9 ]{2,20}$")) {
		r.respond("The name must have 2 to 20 letters and digits.", 422);
		return;
	}
	if (!regexp_match(score, "^[0-9]{1,7}$") || parse_int(score) > MAX_SCORE) {
		r.respond("That score isn't possible.", 422);
		return;
	}
	uint place = add_score(name, parse_int(score));
	if (place > 0 && !save()) println("The scores could not be saved!");
	json_object answer = {{"place", place}};
	r.respond(answer.stringify(), 200, "application/json");
}

// Returns the place in the table, or 0 if it isn't good enough. Each player has one entry, the best one.
uint add_score(const string&in name, int score) {
	for (uint i = 0; i < table.length(); i++) {
		if (table[i].name.lower() != name.lower()) continue;
		if (table[i].score >= score) return 0;
		table.remove_at(i);
		break;
	}
	uint place = 0;
	while (place < table.length() && table[place].score >= score) place++;
	if (place >= TABLE_LENGTH) return 0;
	table.insert_at(place, entry(name, score));
	if (table.length() > TABLE_LENGTH) table.resize(TABLE_LENGTH);
	return place + 1;
}

bool save() {
	json_array list;
	for (uint i = 0; i < table.length(); i++) {
		json_object o = {{"name", table[i].name}, {"score", table[i].score}};
		list.add(o);
	}
	if (!file_put_contents(DATA_FILE + ".new", list.stringify())) return false;
	file_delete(DATA_FILE);
	return file_move(DATA_FILE + ".new", DATA_FILE);
}

bool load() {
	if (!file_exists(DATA_FILE) && file_exists(DATA_FILE + ".new")) file_move(DATA_FILE + ".new", DATA_FILE); // It ended in the middle of save().
	if (!file_exists(DATA_FILE)) return true; // The first start.
	try {
		json_array@ list = parse_json(file_get_contents(DATA_FILE));
		for (uint i = 0; i < list.length(); i++) {
			json_object@ o = list.get_object(i);
			table.insert_last(entry(o["name"], o["score"]));
		}
		return true;
	} catch {
		// Don't go on: the next save would replace the damaged file, which may still be repaired.
		println(DATA_FILE + " is damaged: " + get_exception_info());
	}
	return false;
}
```

Every value is checked before it is used: the length of the request by `max_body_size`, the name and the score by regular expressions, and the size of the number after that. `[0-9]{1,7}` also makes sure that `parse_int` can't overflow.

The file is written under another name first and then renamed. If the computer loses its power while writing, either the old or the new file is complete. `load()` knows about the short moment in which only the new one exists.

What this server can't know is whether a score is true. The game runs on the computer of the player, who can send any number, and no secret hidden in the game changes that for long. There are only partial answers: refuse what is impossible, keep the date and address of each entry, and delete by hand what looks wrong. If the scores matter, the game itself must run on the server, as in a multiplayer game.

This program listens on 127.0.0.1. To reach it from the internet, let it listen on 0.0.0.0 and give it a certificate for https, see http_server::certificate. You can also put a web server that does https in front of it. In that case every request seems to come from the address of that web server, and the limit of one score every two seconds would apply to everybody together. The project The Harbor shows how to find the real address.

### Recipe 10: Sending a score from the game
```nvgt
// Sends scores in the background, and keeps them for later if that isn't possible.
#pragma console
class score_sender {
	string message; // What to tell the player. Empty as long as there is nothing to tell.
	private http request;
	private bool active = false;
	private string[] queue; // Scores that the server hasn't confirmed yet.
	private string queue_file;
	private timer since_attempt;
	private int pause = 0;

	score_sender(const string&in queue_file) {
		this.queue_file = queue_file;
		if (file_exists(queue_file)) queue = file_get_contents(queue_file).split("\n");
	}
	bool idle { get const { return queue.empty(); } }
	void send(const string&in name, int score) {
		if (queue.length() >= 20) queue.remove_at(0);
		queue.insert_last("name=" + url_encode(name, "&=+#") + "&score=" + score);
		save();
	}
	// Call this in the game loop.
	void update() {
		if (!active) {
			if (queue.empty() || since_attempt.elapsed < pause) return;
			request.max_retries = 1;
			active = request.post("http://127.0.0.1:28081/scores", queue[0]);
			return;
		}
		if (!request.complete) return;
		active = false;
		since_attempt.restart();
		int status = request.status_code;
		string answer = request.response_body;
		if (status == 429) {
			pause = 3000; // We were too fast. Nobody needs to know.
			return;
		}
		if (status == 0 || status >= 500) {
			if (pause != 60000) message = "The score server can't be reached. The score will be sent later.";
			pause = 60000;
			return;
		}
		pause = 0;
		queue.remove_at(0);
		save();
		if (status != 200) {
			message = "The score was not accepted: " + answer;
			return;
		}
		int place = 0;
		try {
			json_object@ o = parse_json(answer);
			place = o["place"];
		} catch {}
		message = place > 0 ? "You are number " + place + " in the table!" : "You had a better score before.";
	}
	private void save() {
		if (queue.empty()) file_delete(queue_file);
		else file_put_contents(queue_file, join(queue, "\n"));
	}
}

void main() {
	score_sender sender("unsent_scores.txt");
	sender.send("Kim", 1500);
	timer giving_up;
	while (!sender.idle && giving_up.elapsed < 15000) {
		wait(5);
		sender.update();
		if (!sender.message.empty()) println(sender.message);
		sender.message = "";
	}
}
```

The player has just finished a game and wants to hear the result, not wait for a server. So the sender works in the background while the final music plays, and its message is spoken when it is there.

A score is written to a file before it is sent, and only removed when the server has answered. If the connection is down, or the player closes the game too early, the score goes out the next time. The scores leave one after the other, because one `http` object handles one request at a time: `post()` returns false while another request is running.

Sending a score twice does no harm here, because the server only keeps the best one of each player. That is a good property to aim for: design requests so that repeating them changes nothing. "Kim has reached 1500" can be repeated, "add 100 to Kim" can't.

### Recipe 11: Reading the table aloud
```nvgt
// Fetches the best scores and turns them into lines for a menu.
#pragma console
string[]@ read_table(const string&in text) {
	string[] lines;
	try {
		json_array@ list = parse_json(text);
		for (uint i = 0; i < list.length() && i < 100; i++) {
			json_object@ o = list.get_object(i);
			lines.insert_last((i + 1) + ": " + string(o["name"]) + ", " + int(o["score"]) + " points");
		}
	} catch {
		lines.resize(0);
	}
	return lines;
}

void main() {
	http request;
	request.get("http://127.0.0.1:28081/scores");
	while (!request.complete) wait(5);
	string[]@ lines = request.status_code == 200 ? read_table(request.response_body) : string[]();
	if (lines.empty()) println("The table can't be shown at the moment.");
	for (uint i = 0; i < lines.length(); i++) println(lines[i]);
}
```

Put the lines into a menu rather than speaking them all at once, so that the player can go through them with the arrow keys and stop at their own name.

### Recipe 12: A web page that shows the table
Friends of your players may want to look at the scores in a browser. This function makes a page out of names and scores, and shows the one thing that every page made by a program has to get right.

```nvgt
// Serves a web page with text that comes from players.
#pragma console
// Makes text safe to put into HTML.
string html(const string&in text) {
	return text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace("\"", "&quot;").replace("'", "&#39;");
}

string scores_page(string[]@ names, int[]@ scores) {
	string page = "<!DOCTYPE html>\n<html lang=\"en\">\n<head><meta charset=\"utf-8\"><title>Best scores</title></head>\n<body>\n<h1>Best scores</h1>\n<ol>\n";
	for (uint i = 0; i < names.length(); i++) page += "<li>" + html(names[i]) + ": " + scores[i] + " points</li>\n";
	return page + "</ol>\n</body>\n</html>\n";
}

void main() {
	http_server server;
	if (!server.start(socket_address("127.0.0.1", 28082))) return;
	string[] names = {"Kim", "<script>alert('gotcha')</script>"};
	int[] scores = {1500, 900};
	println("Open http://127.0.0.1:28082 in a browser. The server stops after a minute.");
	timer running;
	while (running.elapsed < 60000) {
		http_server_request@ r = server.get_request(20 * MILLISECONDS);
		if (@r == null) continue;
		r.set_header("Content-Security-Policy", "default-src 'none'");
		r.respond(scores_page(names, scores), 200, "text/html; charset=utf-8");
	}
}
```

The second player has chosen a program as their name. Without the `html` function, the browser of everybody who looks at the page would run it. Pass every text that isn't your own through such a function, always at the moment when the page is made. The header is a second line of defence, which tells the browser not to run any scripts on this page at all.

The list is an ordered list with a heading, so a screen reader announces how many entries there are and lets the visitor jump to them.

## Connections that stay open
### Recipe 13: A web socket server for a lobby
With http, only the client can begin to speak. For a lobby in which players talk while they wait for a game, the server must be able to send a line at any moment. Web sockets do that, and browsers can use them as well, so somebody without the game could join the conversation from a web page.

```nvgt
// lobby_server.nvgt
#pragma console
const uint16 PORT = 28083;
class visitor {
	web_socket@ connection;
	string name;
	timer last_heard;
	bool pinged = false;
	visitor(web_socket@ connection, const string&in name) {
		@this.connection = connection;
		this.name = name;
		connection.max_payload_size = 1000;
		connection.send_timeout = 200 * MILLISECONDS; // Somebody who doesn't read must not hold up the others.
		connection.receive_timeout = 200 * MILLISECONDS;
	}
	// Returns false if the connection has failed.
	bool send(const string&in text, int flags = WS_FRAME_TEXT) {
		try {
			connection.send_frame(text, flags);
			return true;
		} catch {}
		return false;
	}
}
visitor@[] visitors;

void main() {
	http_server server;
	if (!server.start(socket_address("127.0.0.1", PORT))) {
		println("Port " + PORT + " can't be used.");
		return;
	}
	println("The lobby is open.");
	while (true) {
		http_server_request@ r = server.get_request(10 * MILLISECONDS);
		if (@r != null) welcome(r);
		for (int i = int(visitors.length()) - 1; i >= 0; i--) {
			if (listen_to(visitors[i])) continue;
			string name = visitors[i].name;
			visitors.remove_at(i);
			say_to_all(name + " has left.");
		}
	}
}

void welcome(http_server_request@ r) {
	string name = r.get_parameter("name");
	if (r.path != "/lobby" || !r.is_web_socket) r.respond("This is a web socket server.", 404);
	else if (!regexp_match(name, "^[A-Za-z0-9]{2,20}$")) r.respond("This name isn't possible.", 400);
	else if (visitors.length() >= 50) r.respond("The lobby is full.", 503);
	else {
		web_socket@ connection = r.accept_web_socket();
		if (@connection == null) {
			r.respond("That didn't work.", 400);
			return;
		}
		visitors.insert_last(visitor(connection, name));
		say_to_all(name + " has come in. Visitors: " + visitors.length() + ".");
	}
}

// Returns false when the visitor is gone.
bool listen_to(visitor@ v) {
	try {
		// A few frames per turn, so that nobody can keep the server busy alone.
		for (int i = 0; i < 5 && v.connection.poll(0, SOCKET_SELECT_READ); i++) {
			int flags;
			string text = v.connection.receive_frame(flags);
			int kind = flags & WS_FRAME_OP_BITMASK;
			if (flags == 0 && text.empty()) return false;
			v.last_heard.restart();
			v.pinged = false;
			if (kind == WS_FRAME_OP_CLOSE) return false;
			if (kind == WS_FRAME_OP_PING) v.send(text, WS_FRAME_FLAG_FIN | WS_FRAME_OP_PONG);
			else if (kind == WS_FRAME_OP_TEXT && !text.trim_whitespace().empty()) say_to_all(v.name + ": " + text.trim_whitespace());
		}
	} catch {
		return false; // A broken frame, or one that is too large.
	}
	if (v.last_heard.elapsed > 60000) return false;
	if (v.last_heard.elapsed > 30000 && !v.pinged) {
		v.pinged = true;
		return v.send("", WS_FRAME_FLAG_FIN | WS_FRAME_OP_PING);
	}
	return true;
}

void say_to_all(const string&in text) {
	println(text);
	for (uint i = 0; i < visitors.length(); i++) visitors[i].send(text); // One that fails is noticed by listen_to.
}
```

The connection begins as an ordinary web request, so everything that you want to check, such as the name, comes with the address. Refuse with `respond()`, and only then accept.

Somebody whose computer lost its connection doesn't say goodbye. After 30 seconds of silence the server asks with a ping, which every web socket client must answer with a pong, and after 60 it gives up.

The try block in `listen_to` is not optional. A frame that is too large or malformed throws an exception, and without the block a single bad client would end the server for everybody.

### Recipe 14: A web socket client in a game
`receive_frame()` waits until something arrives, and so does the constructor of `web_socket` until the connection is made. So the connection is opened by an async call, and the loop only reads when there is something to read.

```nvgt
// Talks in the lobby of recipe 13.
#pragma console
web_socket@ open_lobby(string host, uint16 port, string path) {
	http_client client(host, port); // Use https_client for an address that begins with wss.
	http_request request(HTTP_GET, path, HTTP_1_1);
	http_response response;
	return web_socket(client, request, response);
}

class lobby_client {
	bool failed = false;
	string error;
	private async<web_socket@>@ connecting;
	private web_socket@ connection;

	lobby_client(const string&in host, uint16 port, const string&in name) {
		@connecting = async<web_socket@>(open_lobby, host, port, "/lobby?name=" + url_encode(name, "&=+#"));
	}
	~lobby_client() { close(); }
	bool connected { get const { return @connection != null; } }
	bool say(const string&in text) {
		if (!connected) return false;
		try {
			connection.send_frame(text);
			return true;
		} catch { lose(get_exception_info()); }
		return false;
	}
	// Returns the lines that have arrived. Call it in the game loop.
	string[]@ update() {
		string[] lines;
		if (failed) return lines;
		if (@connecting != null) {
			if (!connecting.complete) return lines;
			if (connecting.failed) lose(connecting.exception);
			else @connection = connecting.value;
			@connecting = null;
		}
		try {
			while (connected && connection.poll(0, SOCKET_SELECT_READ)) {
				int flags;
				string text = connection.receive_frame(flags);
				int kind = flags & WS_FRAME_OP_BITMASK;
				if (kind == WS_FRAME_OP_CLOSE || (flags == 0 && text.empty())) lose("The server has closed the connection.");
				else if (kind == WS_FRAME_OP_PING) connection.send_frame(text, WS_FRAME_FLAG_FIN | WS_FRAME_OP_PONG);
				else if (kind == WS_FRAME_OP_TEXT) lines.insert_last(text);
			}
		} catch { lose(get_exception_info()); }
		return lines;
	}
	void close() {
		if (!connected) return;
		try { connection.shutdown(WS_NORMAL_CLOSE); } catch {}
		@connection = null;
	}
	private void lose(const string&in reason) {
		error = reason;
		failed = true;
		@connection = null;
	}
}

void main() {
	lobby_client lobby("127.0.0.1", 28083, "Kim");
	bool greeted = false;
	timer t;
	while (!lobby.failed && t.elapsed < 3000) {
		wait(5);
		string[]@ lines = lobby.update();
		for (uint i = 0; i < lines.length(); i++) println(lines[i]);
		if (lobby.connected && !greeted) greeted = lobby.say("Hello! Is anybody here?");
	}
	if (lobby.failed) println("The lobby can't be reached: " + lobby.error);
	lobby.close();
}
```

Nothing in this program waits for the network except the function that runs on the other thread. If the server is down, the player hears so, and the menus keep working.

`shutdown()` tells the server that you leave on purpose, so that the others hear it at once instead of a minute later.

### Recipe 15: Finding games on the local network
Two people in the same house shouldn't have to read IP addresses to each other. The computer that hosts the game listens for a question, and the others shout this question to the whole local network.

This is the part for the host. It belongs in the loop of the game, next to the `network` object:

```nvgt
// Answers the question whether there is a game here.
#pragma console
const uint16 SEARCH_PORT = 28084;
const string QUESTION = "mygame 3 anybody?"; // The number is the version of the protocol.

class game_beacon {
	private datagram_socket socket;
	private bool active = false;
	string description;
	uint16 game_port;

	game_beacon(uint16 game_port, const string&in description) {
		this.game_port = game_port;
		this.description = description;
		try {
			socket = datagram_socket(socket_address("0.0.0.0", SEARCH_PORT), true);
			active = true;
		} catch {} // The game can still be reached by its address.
	}
	void update() {
		if (!active) return;
		string data;
		socket_address from;
		for (int i = 0; i < 10 && socket.receive_from(data, from); i++) {
			if (data == QUESTION) socket.send_to("mygame 3 here\n" + game_port + "\n" + description, from);
		}
	}
}

void main() {
	game_beacon beacon(28085, "Kim's game, 2 players");
	println("Answering for 20 seconds.");
	timer t;
	while (t.elapsed < 20000) {
		wait(5);
		beacon.update();
	}
}
```

And this is the part for those who search:

```nvgt
// Looks for games on the local network.
#pragma console
const uint16 SEARCH_PORT = 28084;
const string QUESTION = "mygame 3 anybody?";

class found_game {
	string address, description;
	uint16 port = 0;
}

class game_search {
	found_game@[] games;
	private datagram_socket socket;
	private timer since_question;
	private bool asked = false;
	private string target;

	game_search(const string&in target = "255.255.255.255") {
		this.target = target;
		socket = datagram_socket(socket_address("0.0.0.0", 0));
		socket.broadcast = true;
	}
	// Returns true if a new game was found.
	bool update() {
		if (!asked || since_question.elapsed > 1000) {
			asked = true;
			since_question.restart();
			try {
				socket.send_to(QUESTION, socket_address(target, SEARCH_PORT));
			} catch {} // There may be no network at the moment.
		}
		bool found = false;
		string data;
		socket_address from;
		for (int i = 0; i < 20 && socket.receive_from(data, from); i++) {
			string[]@ parts = data.split("\n");
			if (parts.length() != 3 || parts[0] != "mygame 3 here") continue;
			int64 port = parse_int(parts[1]);
			if (port < 1 || port > 65535 || parts[2].length() > 100 || games.length() >= 50) continue;
			string address = from.host;
			bool known = false;
			for (uint g = 0; g < games.length(); g++) {
				if (games[g].address == address && games[g].port == port) known = true;
			}
			if (known) continue;
			found_game game;
			game.address = address;
			game.port = port;
			game.description = parts[2];
			games.insert_last(game);
			found = true;
		}
		return found;
	}
}

void main() {
	game_search search("127.0.0.1"); // Leave the address out to ask the whole local network.
	timer t;
	while (t.elapsed < 2500) {
		wait(5);
		if (search.update()) {
			found_game@ g = search.games[search.games.length() - 1];
			println("Found: " + g.description + ", at " + g.address + " port " + g.port);
		}
	}
	if (search.games.empty()) println("No games were found. You can still type an address.");
}
```

A UDP packet can get lost, so the question is repeated every second. That is also why the search must recognize a game that it already knows.

The first time a program listens on 0.0.0.0, the firewall of the computer may ask the player for permission. Say so in your manual, because the question appears in another window and is easy to miss while a game is running. Some networks, mostly in hotels and schools, don't pass such questions on at all. Always leave the player the possibility to type an address.

### Recipe 16: A remote console over TCP
A server that runs far away needs a way to ask how it is doing. This small console accepts connections from the same computer only, and understands three commands. You can reach it with any telnet program, or with recipe 17.

TCP delivers a stream of bytes, not messages. What was sent in one piece can arrive in three, and three pieces can arrive as one. So the receiver collects what arrives, and only acts when a line is complete.

```nvgt
// A console that can be reached over TCP.
#pragma console
class console_client {
	stream_socket@ connection;
	string buffer;
	timer last_heard;
	console_client(stream_socket@ connection) {
		@this.connection = connection;
		connection.send_timeout = 200 * MILLISECONDS;
	}
	void send(const string&in line) {
		string data = line + "\r\n";
		while (!data.empty()) {
			int sent = connection.send_bytes(data); // This may take only a part.
			if (sent <= 0) throw("can't send");
			data.erase(0, sent);
		}
	}
}

class remote_console {
	private server_socket listener;
	private console_client@[] clients;
	private timer uptime;
	bool stop_requested = false;

	remote_console(uint16 port) {
		listener = server_socket(socket_address("127.0.0.1", port)); // Throws an exception if the port is in use.
	}
	void update() {
		stream_socket@ connection = listener.accept();
		if (@connection != null && clients.length() < 5) {
			console_client c(connection);
			clients.insert_last(c);
			try { c.send("Hello. Commands: status, stop, bye."); } catch {}
		}
		for (int i = int(clients.length()) - 1; i >= 0; i--) {
			bool stays = false;
			try { stays = serve(clients[i]); } catch {} // The connection is broken.
			if (stays) continue;
			clients[i].connection.close();
			clients.remove_at(i);
		}
	}
	private bool serve(console_client@ c) {
		if (c.connection.poll(0, SOCKET_SELECT_READ)) {
			string data = c.connection.receive_bytes(1024);
			if (data.empty()) return false; // The other side has hung up.
			c.last_heard.restart();
			c.buffer += data;
			if (c.buffer.length() > 4096) return false; // Nobody types that much without a line break.
		}
		int end;
		while ((end = c.buffer.find("\n")) >= 0) {
			string line = c.buffer.substr(0, end).trim_whitespace().lower();
			c.buffer.erase(0, end + 1);
			if (line == "status") c.send("Running for " + uptime.elapsed / 1000 + " seconds.");
			else if (line == "stop") {
				c.send("The server will stop.");
				stop_requested = true;
			} else if (line == "bye") return false;
			else if (!line.empty()) c.send("Unknown command.");
		}
		return c.last_heard.elapsed < 600000;
	}
}

void main() {
	remote_console console(28086);
	println("Waiting for commands on port 28086.");
	while (!console.stop_requested) {
		wait(5); // The server would do its real work here.
		console.update();
	}
	println("Stopped.");
}
```

When `poll()` says that there is something to read, but nothing can be read, the other side has closed the connection. That is how TCP tells you.

The console has no password, because it only listens on 127.0.0.1. On a machine that others use too, or if it should listen elsewhere, it needs one. The better way to reach it from outside is an SSH tunnel, which brings its own encryption and login.

### Recipe 17: Talking to a line based TCP server
The other side of recipe 16. The same class works for many old and simple protocols.

```nvgt
// A TCP connection that sends and receives whole lines.
#pragma console
stream_socket@ connect_to(string host, uint16 port) {
	stream_socket s;
	s.connect(socket_address(host, port), 5 * SECONDS); // Also finds the address that belongs to a name.
	return s;
}

class line_connection {
	string error;
	private async<stream_socket@>@ connecting;
	private stream_socket@ connection;
	private string buffer, outgoing;

	line_connection(const string&in host, uint16 port) {
		@connecting = async<stream_socket@>(connect_to, host, port);
	}
	bool active { get const { return error.empty(); } }
	void send(const string&in line) { outgoing += line + "\r\n"; } // Waits here until there is a connection.
	// Call it in the game loop until it returns false.
	bool receive(string&out line) {
		line = "";
		if (@connecting != null) {
			if (!connecting.complete) return false;
			if (connecting.failed) error = "No connection: " + connecting.exception;
			else @connection = connecting.value;
			@connecting = null;
		}
		if (@connection != null) {
			try {
				if (!outgoing.empty() && connection.poll(0, SOCKET_SELECT_WRITE)) {
					int sent = connection.send_bytes(outgoing);
					if (sent > 0) outgoing.erase(0, sent);
				}
				if (connection.poll(0, SOCKET_SELECT_READ)) {
					string data = connection.receive_bytes(4096);
					if (data.empty()) close("The server has closed the connection.");
					buffer += data;
					if (buffer.length() > 100000) close("The server sends nonsense.");
				}
			} catch { close(get_exception_info()); }
		}
		int end = buffer.find("\n");
		if (end < 0) return false;
		line = buffer.substr(0, end).trim_whitespace_right();
		buffer.erase(0, end + 1);
		return true;
	}
	void close(const string&in reason = "closed") {
		if (error.empty()) error = reason;
		if (@connection != null) connection.close();
		@connection = null;
	}
}

void main() {
	line_connection c("127.0.0.1", 28086);
	c.send("status");
	c.send("stop");
	c.send("bye");
	timer t;
	while (c.active && t.elapsed < 8000) {
		wait(5);
		string line;
		while (c.receive(line)) println("Server: " + line);
	}
	println(c.error);
}
```

Lines that arrived just before the end are not lost: they are in the buffer, and `receive()` still returns them after the connection is gone.

### Recipe 18: A network client that comes back by itself
A wireless connection drops for ten seconds, and the player is out of the game. With the `network` class it takes little to connect again. What it needs is a class that knows in which state it is.

```nvgt
// A connection to a game server that is made again when it breaks.
#pragma console
enum link_state { LINK_WAITING, LINK_CONNECTING, LINK_CONNECTED }

class server_link {
	link_state state = LINK_WAITING;
	string[] messages; // What has arrived. Empty it after reading.
	string news; // What has changed, for the player.
	private network net;
	private uint64 peer = 0;
	private string host;
	private uint16 port;
	private timer clock;
	private int pause = 0;

	server_link(const string&in host, uint16 port) {
		this.host = host;
		this.port = port;
	}
	~server_link() {
		if (state != LINK_CONNECTED) return;
		net.disconnect_peer_softly(peer);
		net.request(100); // Let the goodbye leave the computer.
	}
	bool send(const string&in text) { return state == LINK_CONNECTED && net.send_reliable(peer, text, 0); }
	void update() {
		if (state == LINK_WAITING) {
			if (clock.elapsed < pause) return;
			net.destroy();
			if (net.setup_client(2, 1)) peer = net.connect(host, port);
			state = LINK_CONNECTING;
			clock.restart();
			return;
		}
		if (state == LINK_CONNECTING && clock.elapsed > 5000) {
			lose();
			return;
		}
		while (true) {
			const network_event@ e = net.request();
			if (e.type == event_none) return;
			if (e.type == event_connect) {
				state = LINK_CONNECTED;
				pause = 0;
				news = "Connected.";
			} else if (e.type == event_disconnect || e.type == event_disconnect_timeout) {
				if (state == LINK_CONNECTED) news = "The connection was lost.";
				lose();
				return;
			} else if (e.type == event_receive) messages.insert_last(e.message);
		}
	}
	private void lose() {
		state = LINK_WAITING;
		peer = 0;
		pause = pause == 0 ? 1000 : pause * 2; // 1, 2, 4, 8 seconds, but never more than 30.
		if (pause > 30000) pause = 30000;
		clock.restart();
	}
}

network practice; // Plays the server here, so that the example works alone.
void run_practice_server() {
	const network_event@ e = practice.request();
	if (e.type == event_receive) practice.send_reliable(e.peer_id, "You said " + e.message, 0);
}

void main() {
	practice.setup_local_server(28087, 2, 10);
	server_link link("127.0.0.1", 28087);
	bool was_connected = false, interrupted = false;
	timer t;
	while (t.elapsed < 8000) {
		wait(5);
		if (practice.active) run_practice_server();
		link.update();
		if (!link.news.empty()) println(link.news);
		link.news = "";
		if (link.state == LINK_CONNECTED && !was_connected) link.send("hello");
		was_connected = link.state == LINK_CONNECTED;
		for (uint i = 0; i < link.messages.length(); i++) println(link.messages[i]);
		link.messages.resize(0);
		if (!interrupted && t.elapsed > 2000) {
			interrupted = true;
			println("(The server is restarted.)");
			uint64[]@ peers = practice.get_peer_list();
			for (uint i = 0; i < peers.length(); i++) practice.disconnect_peer_softly(peers[i]);
			practice.request(100);
			practice.destroy();
			practice.setup_local_server(28087, 2, 10);
		}
	}
}
```

After a new connection the server knows nothing about the player, since for `network` it is a new peer. So the client must log in again, and your server has to be prepared for a player who comes back while their old connection hasn't timed out yet. The Harbor shows how.

## Defending a server
### Recipe 19: Limiting how often something may happen
Every action that costs something needs a limit: chat lines, logins, scores. A simple pause between two actions is unpleasant for people, who like to write three short lines quickly and then nothing for a minute. A bucket fits better. Each action takes a token out, and tokens come back slowly.

```nvgt
// A rate limiter that allows short bursts.
#pragma console
class bucket {
	double tokens;
	uint64 updated;
	bucket(double tokens) {
		this.tokens = tokens;
		updated = ticks();
	}
}

class rate_limiter {
	private dictionary buckets;
	private double capacity, per_second;
	private timer cleaning;

	// burst actions are possible at once, and afterwards per_second actions each second.
	rate_limiter(double burst, double per_second) {
		capacity = burst;
		this.per_second = per_second;
	}
	bool allow(const string&in key, double cost = 1) {
		if (cleaning.elapsed > 60000) clean();
		bucket@ b;
		if (!buckets.get(key, @b)) {
			@b = bucket(capacity);
			buckets.set(key, @b);
		}
		refill(b);
		if (b.tokens < cost) return false;
		b.tokens -= cost;
		return true;
	}
	uint size { get const { return buckets.size(); } }
	// Forgets everybody whose bucket is full again.
	void clean() {
		cleaning.restart();
		string[]@ keys = buckets.get_keys();
		for (uint i = 0; i < keys.length(); i++) {
			bucket@ b;
			buckets.get(keys[i], @b);
			refill(b);
			if (b.tokens >= capacity) buckets.delete(keys[i]);
		}
	}
	private void refill(bucket@ b) {
		uint64 now = ticks();
		b.tokens += (now - b.updated) / 1000.0 * per_second;
		if (b.tokens > capacity) b.tokens = capacity;
		b.updated = now;
	}
}

void main() {
	rate_limiter chat(4, 2);
	string result;
	for (int i = 0; i < 6; i++) result += chat.allow("Kim") ? "yes " : "no ";
	println("Six lines at once: " + result);
	println("Somebody else: " + (chat.allow("Alex") ? "yes" : "no"));
	wait(1100);
	println("A second later: " + (chat.allow("Kim") ? "yes" : "no"));
	wait(2100);
	chat.clean();
	println("Remembered players: " + chat.size);
}
```

The key can be a player, an address, or both in two limiters. For logins use the name of the account as well as the address: the address alone doesn't stop somebody who has many of them, and the name alone lets anybody lock another player out.

`clean()` is what makes this usable on a server that runs for months. A dictionary that only ever grows is a slow way to run out of memory.

### Recipe 20: Checking what players send
Decide what is allowed, and refuse the rest. The other way round, a list of what is forbidden, always forgets something.

```nvgt
// Functions that check names, numbers and chat lines.
#pragma console
// A name that can also be used as part of a file name.
bool valid_name(const string&in name) {
	return regexp_match(name, "^[A-Za-z][A-Za-z0-9]{1,15}$");
}

// Reads a whole number between two limits. Returns false if the text is anything else.
bool read_number(const string&in text, int64 lowest, int64 highest, int64&out value) {
	value = 0;
	if (!regexp_match(text, "^-?[0-9]{1,15}$")) return false;
	int64 number = parse_int(text);
	if (number < lowest || number > highest) return false;
	value = number;
	return true;
}

// Makes one clean line out of what a player has written. Returns an empty string if nothing is left.
string clean_chat(const string&in text, uint longest = 300) {
	if (text.length() > longest * 4 || !utf8valid(text, false)) return "";
	string result;
	string last;
	int repeated = 0;
	for (uint i = 0; i < text.length(); i++) {
		string c = text.substr(i, 1);
		if (character_to_ascii(c) < 32 || character_to_ascii(c) == 127) c = " "; // Line breaks, tabs and other control characters.
		repeated = c == last ? repeated + 1 : 1;
		last = c;
		if (repeated <= (c == " " ? 1 : 5)) result += c; // "Heeeeeeeeeeelp" becomes shorter.
	}
	result = result.trim_whitespace();
	if (result.length() <= longest) return result;
	result.resize(longest);
	while (!result.empty() && !utf8valid(result, false)) result.resize(result.length() - 1); // Don't cut a letter in half.
	return result;
}

void main() {
	string[] names = {"Kim", "K", "../../etc/passwd", "Kim Lee", "Robert\n"};
	for (uint i = 0; i < names.length(); i++) println(names[i].escape() + ": " + (valid_name(names[i]) ? "valid" : "not valid"));
	string[] numbers = {"5", "-3", "99999999999999999999", "5 apples", ""};
	for (uint i = 0; i < numbers.length(); i++) {
		int64 value;
		println("\"" + numbers[i] + "\": " + (read_number(numbers[i], 1, 100, value) ? "accepted" : "refused"));
	}
	println(clean_chat("  Hello\r\nall\tof    you!!!!!!!!!!!!!!!  "));
	println(clean_chat(string("é") * 400).length() + " bytes are left of 800.");
}
```

A line break in a chat line isn't harmless. In a protocol that separates messages by lines, it lets a player write lines that seem to come from the server. In a log file, it lets them invent entries. And a screen reader that has to read two thousand exclamation marks is out of order for a while.

Check names before you use them in the name of a file. `../../etc/passwd` is the classic, but on Windows a player called `con` or `nul` is a problem as well, because no file can have that name. A prefix such as `p_` in front of every name solves that.

The checks belong on the server. In the client they are a courtesy to the player, who learns of a mistake sooner.

### Recipe 21: Accounts with passwords and tokens
Store a hash of the password and never the password itself. After the login, give the client a token, a long random text that proves who they are, so that the password doesn't have to be sent or kept again.

```nvgt
// Accounts that are safe to store.
#pragma console
class session {
	string name;
	uint64 expires;
	session(const string&in name, uint64 expires) {
		this.name = name;
		this.expires = expires;
	}
}

class account_store {
	private dictionary hashes; // The password hash of each name in lower case. Save this one to a file.
	private dictionary sessions; // The key is the hash of the token.
	private string dummy = password_hash("nobody has this password");

	string create(const string&in name, const string&in password) {
		if (!regexp_match(name, "^[A-Za-z][A-Za-z0-9]{1,15}$")) return "The name isn't possible.";
		if (password.length() < 8) return "The password is too short.";
		if (password.length() > 200) return "The password is too long.";
		if (hashes.exists(name.lower())) return "The name is taken.";
		hashes.set(name.lower(), password_hash(password));
		return "";
	}
	// Returns a token, or an empty string if the name or the password is wrong.
	string login(const string&in name, const string&in password, uint milliseconds = 3600000) {
		if (password.length() > 200) return "";
		string stored = dummy;
		bool exists = hashes.get(name.lower(), stored);
		if (!exists) stored = dummy;
		bool right = password_verify(password, stored); // Also done for a name that doesn't exist.
		if (!exists || !right) return "";
		string token = string_to_hex(random_bytes(32));
		if (token.length() != 64) return "";
		sessions.set(string_hash_sha256(token), @session(name.lower(), ticks() + milliseconds));
		return token;
	}
	// Returns the name that belongs to a token, or an empty string.
	string check(const string&in token) {
		string key = string_hash_sha256(token);
		session@ s;
		if (!sessions.get(key, @s)) return "";
		if (ticks() < s.expires) return s.name;
		sessions.delete(key);
		return "";
	}
	void logout(const string&in token) { sessions.delete(string_hash_sha256(token)); }
}

void main() {
	account_store accounts;
	println("Short password: " + accounts.create("Kim", "1234"));
	println("Good password: " + accounts.create("Kim", "seven quiet wolves"));
	println("Again: " + accounts.create("KIM", "another password"));
	println("Wrong login: \"" + accounts.login("Kim", "seven loud wolves") + "\"");
	string token = accounts.login("Kim", "seven quiet wolves", 500);
	println("The token has " + token.length() + " characters and belongs to " + accounts.check(token));
	println("A guess belongs to \"" + accounts.check("0123456789abcdef") + "\"");
	wait(600);
	println("Later it belongs to \"" + accounts.check(token) + "\"");
}
```

`password_hash` is slow and uses 19 megabytes of memory on purpose. For a player who logs in once, nobody notices. For somebody with a stolen list who wants to try a billion passwords, it is the difference between a day and a lifetime. It also means that logins must be limited, with recipe 19, because each attempt costs your server that work too.

A name that doesn't exist takes as long as a wrong password, and both give the same answer. Otherwise anybody could find out which names have an account.

`random_bytes` gives numbers that nobody can predict. `random()` is made for games, and its results can be calculated by somebody who has seen enough of them.

The server keeps only a hash of each token. The tokens are long and random, so a fast hash is enough here, unlike for passwords.

All of this protects what is stored. On the way to the server, the password needs an encrypted connection, that is https. The `network` class doesn't encrypt, so don't send passwords through it.

## Mail
### Recipe 22: Sending a mail from a server
A server that has a problem at three in the morning can write to you. Mail servers answer slowly, so the message is sent by an async call.

```nvgt
// Sends a mail to the administrator in the background.
#pragma console
class mail_settings {
	string host, user, password, sender, recipient;
	int port = 587;
	bool encrypted = true;
}

// Runs on another thread. Returns an error, or an empty string.
string send_mail(mail_settings@ settings, string subject, string text) {
	smtp_client client;
	client.host = settings.host;
	client.port = settings.port;
	client.use_ssl = settings.encrypted;
	client.timeout = 15;
	if (!client.connect()) return "No connection: " + client.last_error;
	if (!settings.user.empty() && !client.login(settings.user, settings.password)) return "Login refused: " + client.last_error;
	mail_message message;
	message.sender = settings.sender;
	message.add_recipient(settings.recipient);
	message.subject = subject;
	message.set_content(text);
	string error;
	if (!client.send_message(message)) error = "Not sent: " + client.last_error;
	client.close();
	return error;
}

void main() {
	mail_settings settings;
	settings.host = "smtp.example.com";
	settings.user = "server@example.com";
	settings.password = file_get_contents("mail_password.txt").trim_whitespace(); // Never write it into the script.
	settings.sender = "server@example.com";
	settings.recipient = "me@example.com";
	async<string> sending(send_mail, @settings, "The disk is nearly full", "Only 200 megabytes are left.");
	while (!sending.complete) wait(5); // The server would go on here.
	if (sending.failed) println("Failed: " + sending.exception);
	else println(sending.value.empty() ? "The mail is on its way." : sending.value);
}
```

Replace the names by those of your own mail provider. Most of them need a password made for programs, which you create in the settings of your account.

This belongs on a server. A game that you give away must not contain the password of a mail account, because the first person who finds it will send advertisements with it. If players should be able to write to you from the game, let the game send the text to your own server by http, and let the server send the mail.

Limit it, for example to one mail per hour for the same problem. A full disk is reported in a loop that runs two hundred times per second.

## When it doesn't work
Work through these questions in order. Most problems are found at the first or second one.

1. Does the server run at all, and has `start()`, `bind()` or `setup_server()` returned true or not thrown an exception? A port that is still in use is the most common reason.
2. Does it work on the same computer with 127.0.0.1? If so, the programs are fine, and the network is the problem.
3. Does the server listen on 127.0.0.1 only? Then nobody else can reach it. 0.0.0.0 means every address of the computer.
4. Does the firewall let the port through, for the right protocol? `network` uses UDP, while `http_server` and `server_socket` use TCP.
5. Is there a home router between the server and the internet? It must forward the port to the computer.
6. What does the other side say? Print `status_code` and `response_body` before you interpret them. The reason is often written there in plain English.
