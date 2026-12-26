# Pack Files and Security Tutorial

An audio game can easily have hundreds of sounds. A pack file stores all of them in a single file, which is easier to distribute than a big directory, and which players can't open by accident. The pack can even be put inside the executable of your game.

In this tutorial, you will create a pack, load sounds from it, embed it in a compiled game and encrypt it. You will then see how to encrypt other data, and what encryption can and can't do for a game. This last point matters: many developers believe that their files are safe when they are not.

You should already know how to play a sound and how to compile a game.

## Creating a pack

A pack is made by a small script that you run on your own computer each time your sounds change. It is not a part of the game. Begin with a simple one:

```NVGT
void main() {
	pack_file p;
	if (!p.create("example.dat")) {
		alert("Error", "The pack could not be created.");
		return;
	}
	p.add_memory("welcome.txt", "Welcome to the game!");
	p.add_memory("levels/1.txt", "A quiet forest.");
	p.close(); // The pack can't be used before this.
	alert("Done", "The pack was created.");
}
```

The add_memory method adds a string. To add a file from the disk, call add_file with the path of the file, then the name that it will have in the pack. The names are simply text: a slash in a name looks like a directory, but you don't need to create anything for it. Uppercase and lowercase letters are different in these names, even on Windows, where they are the same in the names of normal files. If you only use lowercase, you avoid sounds that work before you make the pack and are not found afterwards.

You certainly don't want to write one line for each of your sounds. The following script adds all of the files of a directory named sounds, and of the directories inside it:

```NVGT
int added = 0;
string[] errors;

// Adds the files of a directory, then calls itself for each directory inside it.
void add_directory(pack_file@ p, const string&in directory, const string&in prefix) {
	string[]@ files = find_files(directory + "/*");
	for (uint i = 0; i < files.length(); i++) {
		if (p.add_file(directory + "/" + files[i], prefix + files[i])) added++;
		else errors.insert_last(directory + "/" + files[i]);
	}
	string[]@ directories = find_directories(directory + "/*");
	for (uint i = 0; i < directories.length(); i++)
		add_directory(p, directory + "/" + directories[i], prefix + directories[i] + "/");
}

void main() {
	if (!directory_exists("sounds")) {
		alert("Error", "There is no directory named sounds here.");
		return;
	}
	pack_file p;
	if (!p.create("sounds.dat")) {
		alert("Error", "The pack could not be created.");
		return;
	}
	add_directory(p, "sounds", "");
	p.close();
	if (errors.empty()) alert("Done", added + " files were added.");
	else alert("Some files could not be added", join(errors, "\n"));
}
```

A file named `sounds/steps/grass1.ogg` is now called `steps/grass1.ogg` in the pack.

A pack can't be modified once it has been closed. To change something, create it again. A pack is not compressed either, so use a compressed format such as OGG for long sounds.

## Reading a pack

Open the pack with the open method, then ask for a file with get_file. You receive a datastream, which is read exactly like a file on the disk.

```NVGT
void main() {
	// Create a pack, so that this example can be run on its own.
	pack_file p;
	p.create("example.dat");
	p.add_memory("welcome.txt", "Welcome to the game!");
	p.add_memory("levels/1.txt", "A quiet forest.");
	p.close();

	if (!p.open("example.dat")) {
		alert("Error", "The file example.dat is missing or damaged. Please install the game again.");
		return;
	}
	string[]@ names = p.list_files();
	names.sort_ascending();
	alert("The pack contains", join(names, ", ")); // Displays levels/1.txt, welcome.txt.
	if (p.file_exists("levels/1.txt")) {
		datastream@ stream = p.get_file("levels/1.txt");
		alert("Level 1", stream.read()); // Displays a quiet forest.
		stream.close();
	}
	p.close();
	file_delete("example.dat");
}
```

Always check what open returns. If the pack is missing, the player should hear a clear message instead of a game without any sound.

## Playing sounds from a pack

You could pass the pack to each sound that you load, but there is a simpler way. Assign the pack to the sound_default_pack property once, at the beginning of the game. All of the sounds are then loaded from it, including those of the sound_play function and the sound pool, without changing anything else.

This program needs the sounds.dat file of the script above, with a sound called explosion.ogg:

```NVGT
pack_file sounds;

bool open_sounds() {
	if (!sounds.open("sounds.dat")) return false;
	@sound_default_pack = sounds;
	return true;
}

void main() {
	if (!open_sounds()) {
		alert("Error", "The file sounds.dat is missing or damaged. Please install the game again.");
		return;
	}
	show_window("Pack example");
	sound explosion;
	if (!explosion.load("explosion.ogg")) {
		alert("Error", "The sound explosion.ogg is not in the pack.");
		return;
	}
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_SPACE)) {
			explosion.seek(0);
			explosion.play();
		}
	}
}
```

While a default pack is set, sounds are only looked for in the pack, and not on the disk. To load one sound from the disk, pass null as the second argument of load. To stop using the pack, assign null to the property with `@sound_default_pack = null;`.

In BGT, this was done with the set_sound_storage function.

During development, making the pack again after each change is tedious. You can use the pack only if it is there:

```NVGT
pack_file sounds;

// The prefix to put before the name of each sound.
string sound_directory = "";

void main() {
	if (sounds.open("sounds.dat")) @sound_default_pack = sounds;
	else sound_directory = "sounds/"; // No pack, so use the files on the disk.
	alert("Sounds are loaded from", sound_directory.empty() ? "the pack" : "the directory");
	sound explosion;
	explosion.load(sound_directory + "explosion.ogg");
}
```

## Distributing the pack with the game

There are two ways to give the pack to your players.

### As a separate file

Write this line at the top of your main script:

`#pragma asset "sounds.dat"`

When you compile, NVGT copies the file next to your game in the right place for each system. In the script, open it as before, with `sounds.open("sounds.dat")`.

### Inside the executable

Write this line instead:

`#pragma embed "sounds.dat"`

The content of the pack becomes a part of the executable file, and there is no other file to distribute. To open an embedded pack, put an asterisk before its name:

```NVGT
#pragma embed "sounds.dat"

pack_file sounds;

void main() {
	if (!sounds.open("*sounds.dat")) {
		alert("Error", "The sounds can't be opened.");
		return;
	}
	@sound_default_pack = sounds;
	alert("Number of sounds", sounds.file_count);
}
```

The quotes in the pragma line are only required if the name contains spaces, but it's a good habit to always write them.

When you run the script from source, nothing is embedded yet. NVGT knows this, and opens the pack on the disk instead, so the same code works in both cases. The pack must therefore exist before you run or compile the game.

A relative path starts at the directory of the main script. If the pack is in another directory, write the whole path in the pragma line, but only the name of the file when you open it. A pack embedded with `#pragma embed "data/sounds.dat"` is opened with `*sounds.dat`. For this reason, two embedded packs can't have the same filename.

### Differences with BGT

* In BGT, a pack was embedded with `#include "sounds.dat"`. In NVGT, `#include` is only for scripts.
* BGT allowed one pack for each game, which was opened with the name `*`. In NVGT, you can embed as many as you want, each with its own line, and open each one by its name.
* The name `*` alone still works, so that old scripts don't need to be changed. With several packs, it opens the one whose `#pragma embed` line comes first.
* The format of the packs is different. Packs made by BGT must be created again with NVGT.

### Which one is better?

An embedded pack is convenient for a small game. If you have hundreds of megabytes of sounds, a separate file is preferable. When you publish an update that only changes the code, players don't have to download all of the sounds again.

Embedding is not a protection. The content of the pack is copied into the executable as it is, so if the pack is not encrypted, the sounds can be extracted from it.

## Encrypting a pack

If you open an unencrypted pack with a text editor, you can read the names of the files, and any program that looks for sounds in other files can extract them. To prevent this, give a key to the create method, and the same one to the open method:

```NVGT
const string PACK_KEY = "replace this with a long random text";

void main() {
	pack_file p;
	if (!p.create("secret.dat", PACK_KEY)) return;
	p.add_memory("ending.txt", "The butler did it.");
	p.close();
	alert("Without the key", p.open("secret.dat") ? "The pack opens." : "The pack does not open."); // It does not open.
	alert("With a wrong key", p.open("secret.dat", "another key") ? "The pack opens." : "The pack does not open."); // It does not open.
	if (p.open("secret.dat", PACK_KEY)) {
		datastream@ stream = p.get_file("ending.txt");
		alert("With the right key", stream.read()); // Displays the ending.
		stream.close();
	}
	p.close();
	file_delete("secret.dat");
}
```

Everything else works as before: you can embed an encrypted pack, and use it as the default pack for sounds.

To obtain a good key, run this once and copy the result into your scripts:

```NVGT
void main() {
	string key = string_to_hex(random_bytes(32));
	clipboard_set_text(key);
	alert("A new key was copied to the clipboard", key);
}
```

Here is what the encryption does exactly. The contents and the names of the files are encrypted with the XChaCha20 cipher. The key of the cipher is the BLAKE2b hash of the text that you give, and a random number stored at the beginning of the pack makes each pack different. The cipher itself is solid, but there are two things that it doesn't do:

* It doesn't make a short key strong. The hash is quick to compute, so a program can try many words. This is why the key should be long and random.
* It doesn't detect modifications. If somebody changes some bytes of the pack, they are decrypted into other bytes and nothing tells you.

If the key has to be a password, for example because the players type it to open a bonus pack, pass true as the third argument: `p.create("bonus.dat", password, true)`. The key is then derived from the password in a way that is slow on purpose, so trying many words takes very long. The open method recognizes such a pack by itself. For a long random key that is stored in the game, this has no advantage.

## The key is in your game

Your game must be able to open the pack without asking anything to the player. So the key is in the game, and the game is on the computer of the player. Somebody with the right tools can find it, or can simply wait until your game has decrypted a sound and copy it from memory. The sounds can also be recorded while they are played.

There is no way around this. Cutting the key into pieces, computing it when the game starts, or encrypting twice with two keys makes the search a bit longer, but all of the pieces are still there. Deriving the key from the hardware of the computer doesn't work for a pack, since all of the players receive the same one.

So what is an encrypted pack good for? It keeps honest and curious people from hearing the ending before they reach it, and from reusing your sounds without thinking. For most games, this is all that is needed. Spend your time on the game rather than on more complicated protections, which mostly create problems for the people who play normally.

Some advice that remains useful:

* Never put in a game a key or a password that opens something else, such as your server, your email or your website. Suppose that everyone can read it.
* Use a different key for each game and each purpose.
* Don't publish the script that contains the key, for example in a public repository. Put the key in a small separate file that you include, and don't share that file.
* If you use sounds from a commercial library, read its license. Some require that the sounds can't be extracted easily, and an encrypted pack is what they usually have in mind.

## Encrypting other data

### Strings

The string_aes_encrypt and string_aes_decrypt functions encrypt a string of any kind, for example a saved game:

```NVGT
void main() {
	string key = "replace this with a long random text";
	string encrypted = string_aes_encrypt("level 5, 300 coins", key);
	file_put_contents("game.sav", encrypted);

	string text = string_aes_decrypt(file_get_contents("game.sav"), key);
	if (text.starts_with("level ")) alert("Loaded", text);
	else alert("Error", "The saved game is damaged.");
	file_delete("game.sav");
}
```

They use AES with a 256 bit key in CBC mode. The key and the initialization vector both come from the SHA-256 hash of the text that you give as the key. As a result, the same data encrypted with the same key always gives the same result, and there is no check that the data was not modified. A wrong key usually gives an empty string, but sometimes meaningless data, so verify what you receive, as the example does. The page of string_aes_encrypt gives the details.

For new data, prefer string_encrypt_authenticated and string_decrypt_authenticated. They detect a wrong key and any modification with certainty, make a short password much harder to guess, and give a different result each time. Each call takes about a tenth of a second, so they are meant for a saved game rather than for thousands of small pieces of data.

The Serialization Tutorial shows how to save a whole game in this way.

### Files

For something too big to be kept in a string, use the asset_encryptor and asset_decryptor streams. They encrypt what passes through them, in the same way as an encrypted pack:

```NVGT
void main() {
	string key = "replace this with a long random text";
	file output;
	if (!output.open("story.dat", "wb")) return;
	asset_encryptor encryptor(output, key);
	encryptor.write("Once upon a time, ");
	encryptor.write("there was a small robot.");
	encryptor.close();
	output.close();

	file input;
	if (!input.open("story.dat", "rb")) return;
	try {
		asset_decryptor decryptor(input, key); // Throws an exception if the key is wrong.
		alert("The story", decryptor.read());
		decryptor.close();
	} catch {
		alert("Error", get_exception_info());
	}
	input.close();
	file_delete("story.dat");
}
```

If you encrypt sound files one by one with asset_encryptor instead of using a pack, assign the key to the sound_default_decryption_key property, and they will be decrypted when they are loaded. This property has nothing to do with encrypted packs, whose key is given to the open method.

## Checking that a file is the right one

Encryption doesn't tell you whether a file was modified, but a hash does, as long as the expected hash is in a place that you trust. For example, if your game downloads new sounds, it can get the hash from your website through https, and compare it with the one of the file:

```NVGT
bool is_file_right(const string&in filename, const string&in expected_hash) {
	if (!file_exists(filename)) return false;
	return string_hash_sha256(file_get_contents(filename)) == expected_hash;
}

void main() {
	file_put_contents("update.dat", "new sounds");
	string expected = string_hash_sha256("new sounds"); // In a real game, this would come from your website.
	alert("Before", is_file_right("update.dat", expected) ? "The file is right." : "The file is wrong."); // It is right.
	file_put_contents("update.dat", "other sounds");
	alert("After", is_file_right("update.dat", expected) ? "The file is right." : "The file is wrong."); // It is wrong.
	file_delete("update.dat");
}
```

This is useful against damaged downloads, and against a file that was replaced on its way. It doesn't help against the player, who controls both the file and the game. In particular, writing the hash of a saved game inside the saved game protects nothing, since anyone who can modify one can compute the other again.

## Online games

In an online game, cheating is a real problem because it spoils the game of other people. The rule is that the server never trusts what a player's program says. The program says "I press the fire key", not "I have killed this monster", and the server decides what happens. The server also keeps the inventories and the scores. Then it no longer matters whether somebody modifies their copy of the game.

If players have accounts, be careful with their passwords, because many people use the same one everywhere:

* Never write passwords in a file or a database, even encrypted.
* The string_hash functions are not made for passwords, with or without a salt. They are so fast that a stolen list can be attacked by trying billions of words. Use password_hash and password_verify, which are slow on purpose, for accounts.
* The network class doesn't encrypt what it sends. Send passwords through https only.

The introduction of the Security section of the reference summarizes what each function can and can't do.

## A complete example

This project has two scripts in the same directory. The first one creates the pack. So that you can try it without having any sound, it makes them with the tone_synth class. Save it as `make_pack.nvgt` and run it once.

```NVGT
const string PACK_KEY = "replace this with a long random text";

bool add_tone(pack_file@ p, const string&in name, double frequency, int length) {
	tone_synth synth;
	synth.freq_ms(frequency, length);
	if (!synth.write_wave_file("temporary.wav")) return false;
	bool success = p.add_file("temporary.wav", name);
	file_delete("temporary.wav");
	return success;
}

void main() {
	pack_file p;
	if (!p.create("game.dat", PACK_KEY)) {
		alert("Error", "The pack could not be created.");
		return;
	}
	bool success = add_tone(p, "low.wav", 220, 200) and add_tone(p, "high.wav", 880, 200);
	success = success and p.add_memory("help.txt", "Press the up arrow if the sound is high, and the down arrow if it is low. Press escape to quit.");
	p.close();
	if (success) alert("Done", "The pack was created.");
	else alert("Error", "Some files could not be added.");
}
```

The second one is the game. Save it as `game.nvgt`. You can run it or compile it. Once it is compiled, delete game.dat: the game still works, because it uses the pack that is inside the executable.

```NVGT
#pragma embed "game.dat"
#include "speech.nvgt"

const string PACK_KEY = "replace this with a long random text"; // The same as in make_pack.nvgt.
pack_file assets;

string read_text(const string&in name) {
	if (!assets.file_exists(name)) return "";
	datastream@ stream = assets.get_file(name);
	string text = stream.read();
	stream.close();
	return text;
}

void main() {
	if (!assets.open("*game.dat", PACK_KEY)) {
		alert("Error", "The game can't open its sounds.");
		return;
	}
	@sound_default_pack = assets;
	sound low, high;
	if (!low.load("low.wav") or !high.load("high.wav")) {
		alert("Error", "A sound is missing.");
		return;
	}
	show_window("High or low");
	speak(read_text("help.txt"));
	int score = 0;
	bool is_high = false;
	bool playing = false; // True while the game waits for an answer.
	timer pause;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (!playing) {
			if (pause.elapsed < 1500) continue;
			is_high = random(0, 1) == 1;
			if (is_high) {
				high.seek(0);
				high.play();
			} else {
				low.seek(0);
				low.play();
			}
			playing = true;
			continue;
		}
		bool up = key_pressed(KEY_UP);
		bool down = key_pressed(KEY_DOWN);
		if (!up and !down) continue;
		if (up == is_high) {
			score++;
			speak("Right! " + score);
		} else speak("Wrong.");
		playing = false;
		pause.restart();
	}
	alert("Your score", score);
}
```

To go further, replace the tones with your own sounds, use the script that adds a whole directory, and put the key in a separate file that both scripts include.

## Summary

* Create your packs with a separate script, and use sound_default_pack in the game.
* Embed a pack with `#pragma embed "name.dat"` and open it with `*name.dat`.
* Give a long random key to hide the contents from curious people, and don't expect more from it.
* Encryption hides data, but it doesn't prove that the data was not modified.
* Everything that must not be cheated with belongs on a server.
