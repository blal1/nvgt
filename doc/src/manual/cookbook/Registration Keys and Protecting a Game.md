# Registration Keys and Protecting a Game

You have worked on a game for two years and you would like to sell it. How do you give the full version to those who paid, and not to everybody? BGT had a tutorial about this, whose conclusion was honest: no protection holds against somebody who really wants to break it. This is still true. But the tools are better now, and one of them, the digital signature, solves the oldest problem of registration keys.

This page explains what is really possible, then builds a complete system: a tool that creates your keys, a tool that makes a license for each customer, and a game that accepts it. After that come trials, the identification of computers, checks on the internet, and the encryption of saved games and packs. The last sections say what an attacker can always do, and which mistakes to avoid.

You should know functions, classes and arrays. The programs that contain `#pragma console` are run from a command prompt and write their results there. The page Files and Streams in Depth explains the streams that are used here, and the Pack Files and Security Tutorial explains encryption from the beginning.

## What is really possible

Your game runs on a computer that belongs to somebody else. That person can read every file of the game, look at its memory and change its code. Whatever you do to check a license ends with a decision, "registered" or "not registered", and this decision can be changed in the program itself. No trick removes this fact. It can only take more or less time to find the place.

So don't ask "how do I make it impossible to copy my game?" Ask these questions instead:

* Can an honest customer register in one minute, with a screen reader, without writing to me?
* Is it clear to everyone who has a license and who doesn't, so that giving the game to all your friends isn't something that happens without thinking?
* If somebody publishes a program that creates false keys, does the whole system fall? With a good design, such a program can't exist.
* If I stop selling the game in ten years, can people still play what they bought?

There is one protection that works completely: what you don't deliver can't be copied from you. If the free version of your game contains the first three levels, and the others are simply not in it, nobody can unlock them there. Many small developers do only this. They offer a demo to everyone, and send customers a link to the full game. No keys, no server, and no support for lost codes. A customer can still give the full game to a friend, but we have just seen that this is true of every system. Consider this seriously before you read on.

A key becomes useful when you want a single download for everyone, when you want the name of the owner in the game, or when you sell additions.

## Why scrambled names are not enough

In many older games, the key was computed from the name of the customer. The game took the name, mixed it in a complicated way, and compared the result with the key that was typed. The developer had a small program that did the same calculation.

The weakness is not that the mixing was too simple. It is that the game must contain the calculation in order to check the key. Whoever finds it can compute a key for any name, and publish a program that does so. A stronger hash or a secret text mixed with the name changes nothing, because they are in the game too.

A signature separates the two roles. You have a private key, which can sign, and a public key, which can only verify. The game contains the public key. Finding it is easy and useless, because nobody can make a signature with it. The program that creates false licenses can't be written, unless your private key is stolen.

NVGT has the Ed25519 signature, in four functions. Here they are in the smallest possible program:

```nvgt
#pragma console

void main() {
	string private_key = ed25519_generate_private_key(); // Stays with you, always.
	string public_key = ed25519_get_public_key(private_key); // Goes into the game.

	string message = "This copy belongs to Alex.";
	string signature = ed25519_sign(message, private_key);

	println(ed25519_verify(message, signature, public_key)); // true
	println(ed25519_verify("This copy belongs to Sam.", signature, public_key)); // false
	println(signature.length(), "bytes"); // 64 bytes
}
```

Note that the message is not hidden. A signature doesn't encrypt anything. It proves that the text was written by the owner of the private key, and that not a single letter was changed since.

This has a price. The signature takes 64 bytes, so a license is a block of some 160 letters and digits and not a code of 16 characters that somebody types. Nobody should have to type that. Your customers will copy it from an email or receive it as a file, which is also easier with a screen reader. If you need a short code, the section about checking online shows how to exchange one for a license.

## First tool: create your keys

Run this program once, on your own computer, and keep what it creates for as long as you sell the game. It writes the private key to a file that is encrypted with a password.

```nvgt
// make_keys.nvgt
#pragma console

void main() {
	if (file_exists("private_key.dat")) {
		println("There is a private key here already. Without it, you can't make licenses for the games that you have published, so it is not replaced.");
		return;
	}
	print("Choose a password to protect the private key: ");
	string password = cin.read_line().trim_whitespace();
	if (password.length() < 8) {
		println("Please use at least 8 characters.");
		return;
	}
	string private_key = ed25519_generate_private_key();
	if (!file_put_contents("private_key.dat", string_encrypt_authenticated(private_key, password))) {
		println("The key could not be written.");
		return;
	}
	println("The private key is in private_key.dat. Make a copy of it in a safe place.");
	println("Put this public key in your game:");
	println(string_to_hex(ed25519_get_public_key(private_key)));
}
```

Two accidents are possible with the private key. If you lose it or forget the password, you can't make any more licenses for the versions that are out, and need to publish an update with a new public key. If somebody steals it, they can make as many licenses as they like. So make a copy, and never put the file in the folder of the game, in a public repository or in an email. The password that you type is visible in the console, so do this when nobody is looking over your shoulder.

## What a license contains

It is tempting to sign only the name of the customer. A little more information helps you later:

* The name of the product. Without it, a license for your cheapest game would open all of them if they use the same public key.
* The name of the owner. The game can say "Registered to Alex" when it starts. That is friendly, and it reminds people that the license is personal.
* The number of the order. If a license appears on a public website, you know which one it is.
* A date of expiry, or 0 for a license that never ends. This is meant for testers and journalists. Don't let a game that somebody bought expire.

All of this is written to a datastream, signed, and turned into base32, an encoding that only uses capital letters and the digits 2 to 7. It survives emails well, since nothing depends on uppercase and lowercase or on symbols.

The signature covers one more thing, a fixed text at the beginning, here `license 1`. If you use the same private key for something else one day, such as signing updates or news, a signature made for one purpose can then never be passed off as the other.

## Second tool: make a license

This program asks for the password and the name of the customer, and writes the license to a file that you can attach to an email.

```nvgt
// make_license.nvgt
#pragma console

const string PRODUCT = "my_castle"; // The same as in the game.
const string PURPOSE = "license 1\n"; // The same as in the game.

string ask(const string&in question) {
	print(question + " ");
	return cin.read_line().trim_whitespace();
}

string make_license(const string&in name, const string&in order, int64 expires, const string&in private_key) {
	datastream data;
	data << PRODUCT << name << order << expires;
	string payload = data.str();
	string text = string_base32_encode(ed25519_sign(PURPOSE + payload, private_key) + payload).replace("=", "", true);
	// Cut the text into lines, as some email programs don't like very long ones.
	string result = "BEGIN LICENSE\n";
	for (uint i = 0; i < text.length(); i += 60) result += text.substr(i, 60) + "\n";
	return result + "END LICENSE\n";
}

void main() {
	string private_key;
	if (!string_decrypt_authenticated(file_get_contents("private_key.dat"), ask("Password of the private key:"), private_key)) {
		println("The password is wrong, or private_key.dat is missing.");
		return;
	}
	string name = ask("Name of the customer:");
	string order = ask("Number of the order:");
	int days = parse_int(ask("Days until it expires, or 0 for never:"));
	if (name.empty() or order.empty()) {
		println("The name and the order are required.");
		return;
	}
	int64 expires = days > 0 ? int64(TIME_STAMP) + int64(days) * 86400 : 0;
	string license = make_license(name, order, expires, private_key);
	file_put_contents("license.txt", license);
	print(license);
	println("This was written to license.txt.");
}
```

The two marker lines, BEGIN LICENSE and END LICENSE, have a practical purpose. The customer can select the whole email and copy it, greeting and signature included, and the game finds the license in the middle. Selecting exactly three lines is an unnecessary exercise, in particular with a screen reader.

Keep a list of the licenses that you make, with the order and the address of the customer. People lose their license when they buy a new computer, and it should take you a minute to send it again. If you sell many copies, a server can do the work of this tool when a payment arrives, which the section about checking online discusses.

## In the game: accept a license

The game needs the public key and the function that reads a license. It doesn't contain anything that could make one. The next program is complete. Put your own public key at the top, run it, copy the text of license.txt to the clipboard and press R.

```nvgt
// game.nvgt
const string PRODUCT = "my_castle";
const string PURPOSE = "license 1\n";
const string PUBLIC_KEY = "put the text that make_keys.nvgt has displayed here";

class license {
	string name, order;
	int64 expires = 0;
}

// Returns null if the text is not a valid license, and says why.
license@ read_license(const string&in text, string&out error) {
	error = "No license was found in this text.";
	// Only keep what is between the two markers, if they are there.
	string body = text;
	int start = body.find("BEGIN LICENSE");
	if (start > -1) body = body.substr(start + 13);
	int end = body.find("END LICENSE");
	if (end > -1) body = body.substr(0, end);
	if (body.length() > 5000) return null; // Somebody copied a book.
	// Ignore spaces, line breaks and the > signs of quoted emails.
	if (start > -1) error = "This license is incomplete or damaged. Please copy the whole text again, from the first line to the last.";
	string encoded;
	body = body.upper();
	for (uint i = 0; i < body.length(); i++) {
		if (string("ABCDEFGHIJKLMNOPQRSTUVWXYZ234567").find(body[i]) > -1) encoded += body[i];
	}
	string data = string_base32_decode(encoded);
	if (data.length() <= 64) return null;
	string payload = data.substr(64);
	error = "This license is incomplete or damaged. Please copy the whole text again, from the first line to the last.";
	if (!ed25519_verify(PURPOSE + payload, data.substr(0, 64), hex_to_string(PUBLIC_KEY))) return null;
	// From here on, we know that every byte was written by us.
	datastream stream(payload);
	license result;
	string product;
	stream >> product >> result.name >> result.order >> result.expires;
	if (stream.fail) return null;
	if (product != PRODUCT) {
		error = "This license is for another game.";
		return null;
	}
	if (result.expires != 0 and int64(TIME_STAMP) > result.expires) {
		error = "This license has expired.";
		return null;
	}
	error = "";
	return result;
}

license@ registered; // Null in the demo.

string license_filename() {
	return DIRECTORY_PREFERENCES("My company", "My castle") + "license.txt";
}

void load_license() {
	string error;
	@registered = read_license(file_get_contents(license_filename()), error); // Verified again at each start.
}

void register_from_clipboard() {
	string text = clipboard_get_text(), error;
	license@ found = read_license(text, error);
	if (@found == null) {
		alert("Registration", error + " Copy the email that contains your license, then press R again.");
		return;
	}
	if (!file_put_contents(license_filename(), text)) {
		alert("Registration", "The license is valid but could not be saved, so you will have to enter it again next time.");
	}
	@registered = found;
	alert("Registration", "Thank you, " + found.name + "! The full version is now open.");
}

void main() {
	load_license();
	show_window("My castle");
	if (@registered == null) alert("My castle", "This is the demo, with 3 levels. Press space to play, R to register with the license in the clipboard, or Escape to quit.");
	else alert("My castle", "Registered to " + registered.name + ". Press space to play, or Escape to quit.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_R)) register_from_clipboard();
		if (key_pressed(KEY_SPACE)) alert("Play", @registered == null ? "Levels 1 to 3" : "All levels");
	}
}
```

Let's look at the decisions behind this code.

**The order of the checks.** The signature comes first. Before it is verified, the text can be anything, including something made to confuse your program. Afterwards, the rest is known to be yours.

**What is saved.** The game writes the license itself, as it was received, and not a value such as `registered=1`. Anyone could write that value to a file. The license is verified again at each start, so a file that was changed is worth nothing.

**The messages.** Each failure has its own explanation, and says what to do next. "Invalid key" makes a customer who has paid feel accused. Most failures are texts that were only partly copied.

**The demo.** Nothing is lost when a license is missing. The game goes on as a demo, and it doesn't stop, nag every minute or delete anything.

If your players prefer files, open_file_dialog lets them choose license.txt, and the same function reads its contents. You could also look for a license.txt next to the game when it starts, so that people only have to put the file there.

### Keep the check in one place

You may read advice to hide twenty checks all over the game, to compute with the license inside your code, or to let the game fail strangely after an hour if something looks wrong. Don't. These tricks slow an attacker down a little, and they create bugs that only honest customers meet. A person whose game misbehaves for a mysterious reason writes a bad review, not a request for help. One clear check that you can test is better.

## Tie the content to the license

In the game above, the whole content is in the demo, and one decision keeps it closed. There is a way to make this decision matter less. Encrypt the full version in a pack of its own, and don't put its key in the game. Put it in the license.

Someone who only has the demo then has nothing to decrypt the pack with. Changing the decision in the program doesn't help, because the key is not there. As soon as one license is published, this ends, since the key is the same for everybody. But it moves the problem from "anyone who can change a program" to "somebody who has bought the game and gives their own license away", with their name in it.

```nvgt
#pragma console

const string PURPOSE = "license 2\n"; // Another format, so another purpose.

void main() {
	// On your computer, once for each release of the full content.
	string private_key = ed25519_generate_private_key(); // In reality, the one that you have kept.
	string public_key = ed25519_get_public_key(private_key);
	string content_key = string_to_hex(random_bytes(32));
	pack_file p;
	if (!p.create("full.dat", content_key)) return;
	p.add_memory("levels/4.txt", "The throne room.");
	p.close();

	// On your computer, for each customer.
	datastream data;
	data << "my_castle" << "Alex" << content_key;
	string payload = data.str();
	string signature = ed25519_sign(PURPOSE + payload, private_key);

	// In the game, which receives the payload and the signature.
	if (!ed25519_verify(PURPOSE + payload, signature, public_key)) {
		println("This license is not valid.");
		return;
	}
	datastream stream(payload);
	string product, name, key;
	stream >> product >> name >> key;
	println("With the license:", p.open("full.dat", key) ? p.get_file("levels/4.txt").read() : "The pack is closed.");
	println("Without it:", p.open("full.dat") ? "The pack is open." : "The pack is closed.");
	p.close();
	file_delete("full.dat");
}
```

The license is signed and not encrypted, so a customer who looks inside can find the key of the pack. That is acceptable, as this person has the right to open it.

Keep the same content key for all updates of the game, or old licenses won't open the new pack. If you want to change it for a new major version, send new licenses.

## Trials

There are two kinds of trials, and they are not equally good.

A trial limited in content gives the first levels for as long as people want. It needs no clock and no hidden file, there is nothing to reset, and somebody who comes back after a year can still try the game. Choose it whenever your game can be divided.

A trial limited in time gives everything for some days. The game has to remember when it was started for the first time, and this memory is on the computer of the player, who can delete the file or change the date. The next program shows the logic with a small improvement. It also remembers the latest date that it has seen, so setting the clock back doesn't add any days.

```nvgt
#pragma console

const int TRIAL_DAYS = 14;
const int64 DAY = 86400; // Seconds.

class trial {
	int64 first = 0, latest = 0;
	private string filename;
	trial(const string&in filename) {
		this.filename = filename;
		dictionary@ data = deserialize(file_get_contents(filename)); // Empty the first time.
		data.get("first", first, 0);
		data.get("latest", latest, 0);
	}
	// Returns the number of days that are left, or 0 when the trial is over.
	int start(int64 now) {
		if (first == 0) first = now;
		if (now > latest) latest = now; // Never goes back.
		dictionary data = {{"first", first}, {"latest", latest}};
		file_put_contents(filename, data.serialize());
		int64 used = (latest - first) / DAY;
		return used < TRIAL_DAYS ? int(TRIAL_DAYS - used) : 0;
	}
}

void main() {
	int64 now = TIME_STAMP; // Seconds since 1970, in UTC.
	println("First day:", trial("trial.dat").start(now)); // 14
	println("Five days later:", trial("trial.dat").start(now + 5 * DAY)); // 9
	println("Clock set back:", trial("trial.dat").start(now)); // Still 9
	println("After a month:", trial("trial.dat").start(now + 30 * DAY)); // 0
	file_delete("trial.dat");
}
```

Deleting the file starts a new trial, and you should leave it at that. Some programs hide a second copy of the date somewhere in the system. This is unpleasant for the people who find it, it survives the removal of the game against their will, and it is found within a day by those it is meant to stop.

This logic also has a trap. If the clock of a computer was wrong by ten years on the first day, the trial is over as soon as it is corrected. Let people write to you, and send them a license that expires in two weeks. Your tool can make one already.

Tell the player at each start how many days are left. A game that suddenly stops without warning is a bad way to ask for money.

## Identifying a computer

You can go one step further and make licenses that only work on one computer. The generate_system_id function returns a text that depends on the identifier that the system or the manufacturer gave to the computer or phone. It is empty on the rare systems that don't have one.

Older games use generate_system_fingerprint, which takes the place of generate_computer_id from BGT. If you already sold licenses with it, keep it, because the two functions return different texts. In a new game, prefer generate_system_id: the fingerprint is the same on many phones of one model, and changes when somebody adds memory.

The customer sends you a code, and you sign a license that contains it. The game compares it with the code of the computer it runs on. As the identifier has 64 characters, make something shorter that can be read aloud:

```nvgt
#pragma console

// A code of 16 letters and digits for this computer, such as ABCD-EFGH-IJKL-MNOP, or an empty string if the computer can't be identified.
string machine_code() {
	string id = generate_system_id("my_company/my_castle");
	if (id.empty()) return "";
	string hash = string_hash_sha256(id, true);
	string code = string_base32_encode(hash.substr(0, 10));
	return code.substr(0, 4) + "-" + code.substr(4, 4) + "-" + code.substr(8, 4) + "-" + code.substr(12, 4);
}

// Compares two codes, whether they were typed with or without hyphens, spaces and capital letters.
bool same_code(const string&in a, const string&in b) {
	return a.replace("-", "", true).replace(" ", "", true).upper() == b.replace("-", "", true).replace(" ", "", true).upper();
}

void main() {
	string code = machine_code();
	if (code.empty()) {
		println("This computer can't be identified.");
		return;
	}
	println("The code of this computer is", code);
	string typed = " " + code.lower().replace("-", " ", true); // As somebody might write it in an email.
	println("Recognized:", same_code(typed, machine_code())); // true
}
```

To use it, add the code to the payload in make_license.nvgt, read it in the game after the order, and refuse the license if `same_code` says that it belongs to another computer. Never accept an empty code as equal to another one.

Before you do, think about what it costs:

* The code changes when somebody installs Windows again, resets a phone or buys a new computer. Your customer is then locked out of a game that they paid for, often at the worst moment, and has to wait for your answer.
* Many people have two computers, and a bought game should work on both. Allow several codes in one license.
* It isn't unique. Virtual machines and Linux systems that were copied from the same image can have the same code.
* The function runs on the computer of the player. Somebody who changes the game can make it return any value. It stops the friend who receives a copy, and not the person who breaks the game for everyone.

### Privacy

A fingerprint identifies the computer of a person, and through your list of customers, the person. That makes it personal data, for which many countries have laws. In the European Union, for example, you have to say what you collect and why, protect it, and delete it on request. Some simple rules keep you out of trouble:

* If you don't need it, don't collect it.
* Always pass an application_id, so that the code is different for each game and can't be used to follow somebody from one program to another.
* Send or store the shortened hash only, never the raw facts. Don't use system_node_id, which is the address of the network adapter, or system_node_name, which often contains the name of the owner.
* Say it before you do it, in words that people understand: "To register, the game sends a code that identifies this computer. It contains no name and no files."
* Never use the fingerprint as a password or as an encryption key. It isn't secret, and a saved game that is encrypted with it is lost when the computer changes.

## Checking online

With a server, the customer receives a short code, for example eight letters. The game sends it, and the server answers with a license. You can then count the computers, block a code that was published, and send nothing by hand.

Two mistakes are common. The first is to let the server answer "ok" and the game believe it. Anyone can install a small server on their own computer that always says "ok". The answer has to be signed, so that only yours is accepted. The second is that a recorded answer could be used again. Therefore the game puts a random number in each request, and the server has to include it in what it signs.

In the following program, the server and the game run together on your own computer, so that you can see the whole exchange. In reality they are two programs, and the game never contains the private key.

```nvgt
#pragma console

const string PURPOSE = "activation 1\n"; // Not the same as for licenses.
const int64 DAY = 86400;
const uint MAX_COMPUTERS = 2;

// The server.
class activation_server {
	http_server server;
	private string private_key;
	private dictionary codes; // For each code, the computers that use it. A real server keeps this in a database.
	activation_server(const string&in private_key) { this.private_key = private_key; }
	void add_code(const string&in code) { codes.set(code, string[]()); }

	string answer(const string&in code, const string&in machine, const string&in number, int&out status) {
		status = 400;
		if (code.length() > 32 or machine.length() > 64 or number.length() != 32) return "The request is not valid.";
		status = 403;
		string[]@ computers;
		if (!codes.get(code, @computers)) return "This code doesn't exist.";
		if (computers.find(machine) < 0) {
			if (computers.length() >= MAX_COMPUTERS) return "This code is already in use on " + MAX_COMPUTERS + " computers.";
			computers.insert_last(machine);
		}
		status = 200;
		datastream data;
		data << code << machine << number << int64(int64(TIME_STAMP) + 30 * DAY);
		return string_base64_encode(ed25519_sign(PURPOSE + data.str(), private_key) + data.str());
	}
	void update() {
		http_server_request@ r = server.get_request();
		if (@r == null) return;
		int status = 404;
		string text = "There is nothing here.";
		if (r.path == "/activate" and r.method == "POST") text = answer(r.get_parameter("code"), r.get_parameter("machine"), r.get_parameter("number"), status);
		r.respond(text, status);
	}
}

// The game. Returns true if an answer of the server is valid for this request.
bool check_answer(const string&in answer, const string&in code, const string&in machine, const string&in number, const string&in public_key, int64&out valid_until) {
	valid_until = 0;
	string data = string_base64_decode(answer);
	if (data.length() <= 64) return false;
	string payload = data.substr(64);
	if (!ed25519_verify(PURPOSE + payload, data.substr(0, 64), public_key)) return false;
	datastream stream(payload);
	string signed_code, signed_machine, signed_number;
	int64 until;
	stream >> signed_code >> signed_machine >> signed_number >> until;
	if (stream.fail or signed_code != code or signed_machine != machine or signed_number != number) return false;
	valid_until = until;
	return true;
}

void main() {
	string private_key = ed25519_generate_private_key(); // Only on the server.
	string public_key = ed25519_get_public_key(private_key); // In the game.
	activation_server s(private_key);
	s.add_code("KM4T-9XQA");
	if (!s.server.start(socket_address("127.0.0.1", 0))) {
		println("The server can't be started.");
		return;
	}
	string[] machines = {"computer A", "computer B", "computer A", "computer C"};
	string recorded;
	for (uint i = 0; i < machines.length(); i++) {
		string number = string_to_hex(random_bytes(16)); // A new one for each request.
		http client;
		client.post("http://" + string(s.server.address) + "/activate", "code=" + url_encode("KM4T-9XQA") + "&machine=" + url_encode(machines[i]) + "&number=" + number);
		while (client.running) {
			wait(5); // The game stays alive while it waits.
			s.update();
		}
		int64 until;
		if (client.status_code == 200 and check_answer(client.response_body, "KM4T-9XQA", machines[i], number, public_key, until)) {
			println(machines[i] + ": activated for " + (until - int64(TIME_STAMP)) / DAY + " days");
			recorded = client.response_body;
		} else if (client.status_code == 403) println(machines[i] + ": " + client.response_body);
		else println(machines[i] + ": the server can't be reached, try again later.");
	}
	int64 until;
	println("Old answer to a new request:", check_answer(recorded, "KM4T-9XQA", "computer A", string_to_hex(random_bytes(16)), public_key, until)); // false
}
```

Computers A and B are accepted, A is accepted a second time without being counted again, and C is refused.

The game then saves the answer, together with the random number, and verifies the signature again at each start, like the license before. The date tells it when to ask again. A few rules make this bearable for your customers:

* **Work without the internet.** Ask again long before the date, silently, and only when the network is there. If the server doesn't answer, that is your problem and not a reason to close the game. A generous period matters more than a strict one.
* **Better still, ask only once.** Let the server send a license without a date, as in the first part of this page. The customer never needs your server again. You lose the possibility to block a code later, which is rarely worth its price.
* **Prepare the end.** One day the server will be switched off. Decide now what happens then: a last version that needs no activation, or permanent licenses for everybody.

On the server, give your http_server a certificate so that it uses https, see tls_certificate, or put it behind a web server that does, because the network class and plain http send everything readable. Limit the number of tries for each address, otherwise a program can try codes until one works. For the same reason, make the codes from random_bytes and not from token_gen.nvgt, whose numbers can be predicted. The private key is now on a machine that is connected to the internet, so use a different one from that of your other tools. If the server is broken into, you then only have to replace this one.

If your game is played online anyway, you have the best situation of all. The server knows who has paid, and it doesn't let the others in. There is nothing to break in the game.

## Encrypting saved games and packs

A license proves something. Encryption hides something. They are often confused, so here is which one to use when.

**Saved games.** To discourage players from editing their gold, encrypt the save. The save_game.nvgt include does it if you give it a key. Under the surface, it calls string_encrypt_authenticated, which derives a strong key from yours slowly and notices each modification.

```nvgt
#pragma console
#include "save_game.nvgt"

void main() {
	save_game saves("protected_saves", 1, "a long random text that is different for each game");
	saves.save("castle", {{"gold", 25}});
	string path = "protected_saves/castle.sav";
	println("Readable:", file_get_contents(path).find("gold") > -1); // false
	int gold;
	saves.load("castle").get("gold", gold);
	println("Gold:", gold); // 25
	save_game wrong("protected_saves", 1, "another key");
	println("With another key:", @wrong.load("castle") == null and wrong.error == SAVE_GAME_WRONG_KEY); // true
	directory_delete("protected_saves");
}
```

The key is in your game, so this stops curiosity and not determination. In a game for one player, it hardly matters: people who cheat only change their own experience, and for some of them that is how they enjoy it. When scores are compared between players, the server must decide which ones are possible.

Never tie the encryption of a saved game to the computer or to the license. A person who changes their computer would lose everything.

**Packs.** Give a long random key to the create method of pack_file, and the sounds can't be taken out with a double click. The key is in the game or, as shown above, in the license.

**Packs with a password.** Sometimes the player really has the secret, for example a word that is printed in a book or spoken at the end of a podcast. Such a password is short, so somebody could try a whole dictionary. Pass true as the third argument of create, and the key is derived with Argon2id. Each attempt then takes a noticeable fraction of a second, and trying millions of words becomes expensive.

```nvgt
#pragma console

// People type passwords with other capitals and spaces than you expect.
string clean_password(const string&in text) { return text.trim_whitespace().lower(); }

void main() {
	pack_file p;
	if (!p.create("bonus.dat", clean_password("Silver Falcon"), true)) return;
	p.add_memory("bonus.txt", "You found the secret level.");
	p.close();
	string[] typed = {"golden falcon", " silver falcon "};
	for (uint i = 0; i < typed.length(); i++) {
		if (p.open("bonus.dat", clean_password(typed[i]))) println(p.get_file("bonus.txt").read());
		else println("This is not the right password.");
	}
	p.close();
	file_delete("bonus.dat");
}
```

If you derive keys for something of your own, password_derive_key does the same step alone. It needs a random salt, which isn't secret and is stored with the data. The page Files and Streams in Depth has a complete example.

**Updates and downloads.** Here the signature is the right tool again, and this time it protects the player. Sign the hash and the version of each update, and let the game verify them before it uses the file. Then nobody who takes over your website or the connection can send a harmful program to your players. This is the most valuable use of ed25519_verify, even in a free game.

## What an attacker can always do

Know this list, so that you don't spend weeks on something that can't work:

* Give away a copy that is registered, or a license with its key.
* Change the program so that it no longer asks, or replace your public key in it by another.
* Read any key, password or address that is in your game, however you have hidden it. Splitting a text, turning it into numbers or encrypting it with another key that is also in the game only delays this.
* Read the memory while the game runs, where the sounds and texts are decrypted, or simply record what is played.
* Change the program so that it accepts another library in place of a plugin, and read your code from there. A compiled game verifies the libraries of its plugins, so that replacing the file alone isn't enough, but this check is a part of the program too. Compiling your project for distribution explains it.
* Change the clock, delete files, and restore old ones.
* Pretend to be your server, if the answers are not signed.

What an attacker can't do, if you follow this page:

* Create a license for any name with your private key safe at home.
* Change the name or the date in a license.
* Open a pack whose key was never delivered.
* Win against a server that decides for itself.

Modified copies of games from unknown places can also contain harmful programs. Signing doesn't prevent this, but a cheap, simple and pleasant way to get the real game does more against copies than any check.

The speed_hack_detected and memory_scan_detected properties belong to another subject, cheating in games that are played together. They are hints with false alarms. Never use them to take a paid game away from somebody.

## Mistakes to avoid

* The private key is in the game, in its folder or in a public repository. Search your release for it before you publish.
* The game contains the function that makes licenses, unused. Keep the tools in another folder and never include their files.
* The result of the check is stored as a yes or no in the settings.
* The same payload is accepted for two games, because the name of the product is missing.
* The license is verified after its contents have been used.
* A hash is used where a signature is needed. Everyone can compute a hash again.
* A blocked or expired license deletes saved games. Never touch what the player has made.
* The registration can only be done with the mouse, or shows the code as a picture. Test it with a screen reader and the keyboard, from the email to the thank you message.
* The license is asked for again after each update. Store it in the folder for preferences and not next to the program.
* A payment is refunded, and nobody has thought about what happens then. The simplest answer is: nothing.
* The system has never been tried in the compiled game on a second computer.

## Before you publish

Go through this list with the compiled game:

1. Start without a license. The demo works from beginning to end.
2. Register with the whole email in the clipboard, then with the license alone.
3. Try a license with one letter changed, one that has lost its last line, one for another product, and one that has expired. Each has a clear message, and none stops the game.
4. Close the game and start it again, without the internet. It is still registered.
5. Install a new version over the old one. It is still registered.
6. Open an old saved game.
7. Look for the private key and its password in everything that you are about to upload.
8. Write down what you will do when a customer writes "I lost my key". The best answer is a new copy of it on the same day.

The time that you spend beyond this list is better invested in the game. People who meet a fair price, a demo that runs forever and a developer who answers are the ones who pay, and they are also the only ones who notice how your registration works.
