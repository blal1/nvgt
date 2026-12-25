# Files and Streams in Depth

Sooner or later, every game reads and writes files: levels, options, saved games, high scores, logs, downloads. NVGT does all of this with one idea, the stream. This page starts with the first line of text that you write to a disk, and goes on step by step to file formats of your own, compression, encryption, very large files and folders full of sounds.

You should know variables, functions, arrays and classes. You don't need to know anything about files. Read the sections in order the first time, because each one uses what the previous ones explain. Later, you can come back to a single section when you need it.

All the programs are complete. They begin with `#pragma console` and write their results with println, so run them from a command prompt, for example with `nvgt example.nvgt`, and read the output there. They create their files in the folder of the script and delete them at the end.

If you only want to save the progress of a player, the Serialization Tutorial and the save_game.nvgt include are a shorter way. This page is for everything else, and for those who want to know what happens underneath.

## The shortest way: a whole file at once

Two functions are enough for many games. The first writes a string to a file, the second gives the contents of a file as a string.

```nvgt
#pragma console

void main() {
	if (!file_put_contents("greeting.txt", "Welcome to the castle.\n")) {
		println("The file could not be written.");
		return;
	}
	file_put_contents("greeting.txt", "Mind the dragon.\n", true); // True means: add this at the end.
	string text = file_get_contents("greeting.txt");
	print(text); // Both lines.
	println(text.length(), "bytes"); // 40 bytes.
	file_delete("greeting.txt");
}
```

Without the third argument, file_put_contents replaces everything that the file contained. If the file doesn't exist, it is created, but the folder that should contain it must exist already.

file_get_contents returns an empty string if the file is missing, and also if it is there but empty. When the difference matters, call file_exists first.

These functions have one limit: the whole file is in memory at once. For a text of a few pages or a level, this is nothing. For a recording of an hour, it is a waste, and for a file of several gigabytes, it can fail. The file class doesn't have this limit.

## Opening, using, closing

The file class works in three steps: open the file, read or write as many times as you like, then close it.

```nvgt
#pragma console

void main() {
	file f;
	if (!f.open("inventory.txt", "w")) {
		println("The file could not be created.");
		return;
	}
	string[] items = {"lamp", "rope", "silver key"};
	for (uint i = 0; i < items.length(); i++) f.write(items[i] + "\n");
	f.close();
	println(file_get_size("inventory.txt"), "bytes were written."); // 21 bytes.
	file_delete("inventory.txt");
}
```

The second argument of open is the mode. It says what you are going to do:

* "r" reads a file, which must exist.
* "w" writes a new file. If there is a file with this name already, everything in it is erased as soon as you open it, before you write anything.
* "a" adds to the end of a file, and creates it if necessary.
* "r+" reads and changes a file that exists, without erasing it.
* "w+" and "a+" are like "w" and "a", but you can read as well.

Choosing "w" where you wanted "a" or "r+" is the most expensive mistake that you can make here, because the old contents are gone at once. When you write code that changes a file of the player, test it on a copy.

You may see "rb" and "wb" in other scripts. The letter b was needed in BGT to keep the engine from converting the ends of lines. NVGT never converts anything, so the letter is accepted and has no effect.

Why close the file? What you write doesn't always go to the disk immediately. It waits in memory, because one big write is much faster than a thousand small ones. Closing sends the rest and tells the system that you no longer need the file. Until then, the file on the disk can be incomplete. On Windows, other programs and even other parts of your own game may be refused if they try to read it, and it can't be deleted or renamed. A file object also closes itself when it is destroyed, but if you close it yourself you know when it happens.

## Reading a text line by line

Levels, dialogs and lists are often text files, because you can edit them with any editor. The read_line function gives one line each time that you call it. The question is how to know when to stop. An empty string is not the answer, since a line in the middle of the file can be empty. The fail property is: it becomes true when a read found nothing to return.

```nvgt
#pragma console

void main() {
	// Imagine that you wrote this file in a text editor.
	file_put_contents("monsters.txt", "# name = health\r\nwolf = 30\r\n\r\nbear 80\r\ndragon = 500");
	file f;
	if (!f.open("monsters.txt", "r")) {
		println("monsters.txt is missing.");
		return;
	}
	int number = 0;
	while (true) {
		string line = f.read_line();
		if (f.fail) break; // There was no other line.
		number++;
		line = line.trim_whitespace(); // Also removes the carriage return of Windows.
		if (line.empty() or line.starts_with("#")) continue;
		int equals = line.find("=");
		if (equals < 0) {
			println("Line " + number + " has no equals sign: " + line);
			continue;
		}
		string name = line.substr(0, equals).trim_whitespace();
		int health = parse_int(line.substr(equals + 1).trim_whitespace());
		println(name, "has", health, "health.");
	}
	f.close();
	file_delete("monsters.txt");
}
```

This displays the wolf, then an error for line 4, then the dragon. A few details of this program are worth keeping in all your own:

* The check of fail comes directly after read_line, and before you use the line.
* The last line is read correctly although nothing follows it.
* Lines made on Windows end with two characters, a carriage return and a line feed. read_line only removes the second one. If you compare a line with "wolf" and forget the first one, the comparison fails for no visible reason. trim_whitespace solves this.
* The message says which line is wrong. You will be grateful for it at line 340 of a level.

Some editors put three invisible bytes, called a byte order mark, at the beginning of a text in UTF-8. If the first line of a file is never recognized although it looks right, this is probably why. Remove them after reading the first line: `if (line.starts_with("\xEF\xBB\xBF")) line = line.substr(3);`.

NVGT expects texts in UTF-8. If an old file displays wrong accented letters, it uses another encoding, and the string_recode function can convert it.

## Adding to a file: a log

A log is a file that tells what your game did, which helps you to find a bug that only happens on the computer of somebody else. It has to survive a crash, and this changes how you write it.

```nvgt
#pragma console

file log_file;

void write_log(const string&in text) {
	if (!log_file.active) return; // A missing log must never stop the game.
	datetime now;
	log_file.write(now.format(DATE_TIME_FORMAT_SORTABLE) + " " + text + "\n");
}

void main() {
	if (log_file.open("game.log", "a")) log_file.autoflush = true;
	write_log("The game started.");
	write_log("Loading level 3.");
	println(file_get_size("game.log"), "bytes are on the disk, though the file is still open.");
	log_file.close();
	print(file_get_contents("game.log"));
	file_delete("game.log");
}
```

The autoflush property sends each write to the disk immediately. Without it, the last lines before a crash would be the ones that are lost, and those are exactly the ones you want. The price is speed, so use it for a log and not when you write a hundred thousand small values. To send the data only at certain moments, call the flush function.

Don't put the names of players, their messages or their passwords in a log. People send their logs to others without reading them. The logger.nvgt include does similar work with a customizable date.

## When something goes wrong

Files fail for reasons that have nothing to do with your code. The disk is full, an antivirus holds the file, the player removed a USB key, the game is installed where it isn't allowed to write. NVGT doesn't stop your game with an exception in these cases. The functions simply return false or an empty string, so nothing warns you if you don't look.

Right after a failure, `get_last_error()` returns a code for the reason, and `get_last_error_text()` a description that you can show or write to a log. The code lets the game react to the cases that it knows:

```nvgt
#pragma console

string explain_open_failure(const string&in path) {
	int error = get_last_error(); // Reading the code resets it, so keep it.
	if (error == LAST_ERROR_NOT_FOUND) return "The file " + path + " or its folder doesn't exist.";
	if (error == LAST_ERROR_IN_USE) return "Another program is using " + path + ".";
	if (error == LAST_ERROR_ACCESS_DENIED) return "The system doesn't let the game use " + path + ".";
	return get_last_error_text(); // Whatever else can happen.
}

void main() {
	directory_create("folder_example");
	string[] paths = {"folder_example", "folder_example/missing.txt", "no_such_folder/file.txt"};
	for (uint i = 0; i < paths.length(); i++) {
		file f;
		if (!f.open(paths[i], "r")) println(explain_open_failure(paths[i]));
	}
	directory_delete("folder_example");
}
```

Two rules matter most. First look at what the function returned, because a success doesn't erase an earlier error. And ask for the error immediately, because the next failure replaces it. This works in the same way for packs, sounds, the network and much more. The reference of `get_last_error()` has all the rules, and the last_error_code enum lists the codes.

When you write, opening is only the first thing that can fail. A full disk is noticed later. For a file, write returns the number of bytes that were written, so compare it with the length of your data. If you write many small values, check the good property once at the end instead, after a call to flush. It stays false once something went wrong. `get_last_error()` tells you then whether the disk was full.

Decide what each failure means for the player. A missing log is not worth a word. A saved game that could not be written is worth a clear message, before the game closes.

## Text or values

Until now, we have written text. You can also store numbers in the form that the computer uses in memory. Each has its place:

* Text can be read and corrected by a person. The number 1000000 takes 7 bytes, and you need something to tell where it ends.
* A binary value always has the same size: an int takes 4 bytes, whether it is 5 or 1000000. Reading it back is quick and needs no separator, but a text editor displays nonsense.

Each type has its functions, such as write_int and read_int, write_float and read_float, or write_uint8 and read_uint8 for a small number from 0 to 255. The `<<` and `>>` operators do the same thing in a shorter way, and choose the function by the type of the value.

```nvgt
#pragma console

void main() {
	file f;
	if (!f.open("player.bin", "w")) return;
	f.write_string("Alex"); // The length of the string, then the string.
	f.write_int(75);
	f << 12.5f << uint8(3); // The same with operators: a float of 4 bytes and a single byte.
	f.close();
	println(file_get_size("player.bin"), "bytes"); // 14 bytes: 5, 4, 4 and 1.

	if (!f.open("player.bin", "r")) return;
	string name = f.read_string();
	int health = f.read_int();
	float position;
	uint8 lives;
	f >> position >> lives;
	if (f.fail) println("The file is incomplete.");
	else println(name, health, position, lives);
	f.close();
	file_delete("player.bin");
}
```

Two functions have similar names and do different things. The write function writes the bytes of a string and nothing else, which is what you want for text. The write_string function puts the length in front, so that read_string knows where the string ends, even if it contains line breaks. Use write with read, read_line or read_until, and write_string with read_string. If you mix them, you get strange results: read_string on ordinary text takes the first letter for a length.

There are no names in such a file. The program that reads it must ask for the same types in the same order as the one that wrote it. If you write an int and read an int64, everything after it is shifted, and all the following values are wrong without any error.

## A binary format that can grow

A file that your game writes today will be read by the version of next year. Three habits make this painless, and they cost a few lines:

* Begin with a mark, a few fixed characters that say what the file is. If they are not there, stop. Without it, a player who renames a file could make your game read a picture as a list of scores.
* Follow it with the number of the version of your format.
* Check each count before you believe it. A damaged file can claim to have four billion entries, and a loop would try to read them all.

Here is a table of high scores. In the first version of the game, an entry had a name and a score. The second version added the level that was reached.

```nvgt
#pragma console

const string SCORE_MARK = "SCOR";
const uint8 SCORE_VERSION = 2;
const uint MAX_SCORES = 100;

class score_entry {
	string name;
	int score = 0;
	int level = 1; // The value for entries of version 1, which didn't store it.
}

bool save_scores(const string&in filename, score_entry@[]@ scores) {
	file f;
	if (!f.open(filename, "w")) return false;
	f.write(SCORE_MARK);
	f << SCORE_VERSION << uint(scores.length());
	for (uint i = 0; i < scores.length(); i++) f << scores[i].name << scores[i].score << scores[i].level;
	f.flush();
	bool success = f.good;
	f.close();
	return success;
}

// Returns null if the file can't be used.
score_entry@[]@ load_scores(const string&in filename) {
	file f;
	if (!f.open(filename, "r")) return null;
	if (f.read(SCORE_MARK.length()) != SCORE_MARK) return null; // Not a file of scores.
	uint8 version = f.read_uint8();
	if (version < 1 or version > SCORE_VERSION) return null; // Made by a newer version of the game.
	uint count = f.read_uint();
	if (f.fail or count > MAX_SCORES) return null;
	score_entry@[] scores;
	for (uint i = 0; i < count; i++) {
		score_entry entry;
		f >> entry.name >> entry.score;
		if (version >= 2) f >> entry.level;
		scores.insert_last(entry);
	}
	if (f.fail) return null; // The end is missing.
	return scores;
}

void show(const string&in title, score_entry@[]@ scores) {
	println(title);
	if (@scores == null) {
		println("These scores can't be read.");
		return;
	}
	for (uint i = 0; i < scores.length(); i++) println(scores[i].name + ": " + scores[i].score + ", level " + scores[i].level);
}

void main() {
	// A file from the first version of the game.
	file old;
	old.open("scores.dat", "w");
	old.write(SCORE_MARK);
	old << uint8(1) << uint(2) << "Alex" << 1200 << "Sam" << 950;
	old.close();
	score_entry@[]@ scores = load_scores("scores.dat");
	show("Old file:", scores);

	score_entry best;
	best.name = "Kim";
	best.score = 4000;
	best.level = 7;
	scores.insert_at(0, best);
	save_scores("scores.dat", scores); // The file is of version 2 from now on.
	show("New file:", load_scores("scores.dat"));

	file_put_contents("scores.dat", file_get_contents("scores.dat").substr(0, 20));
	show("Cut file:", load_scores("scores.dat"));
	file_delete("scores.dat");
}
```

The check of fail at the end is enough for all of the entries. Once a read fails, every following read fails too, so nothing is lost by waiting. The count is different: it decides how long the loop runs, so it is checked before.

Never change what version 1 means once players have such files. Add version 3 instead, and keep the code that reads the others.

### Sections that old programs can skip

With the format above, an old game refuses a newer file. Sometimes you want it to read what it understands and to ignore the rest, for example if people exchange maps made with different versions of your editor. For this, divide the file into sections. Each one starts with a short name and its size in bytes. A program that doesn't know a name jumps over it.

```nvgt
#pragma console

void write_section(datastream@ output, const string&in name, const string&in contents) {
	output.write(name); // Always 4 characters.
	output.write_uint(contents.length());
	output.write(contents);
}

void main() {
	file f;
	if (!f.open("forest.map", "w")) return;
	f.write("MAPS");
	write_section(f, "NAME", "The dark forest");
	write_section(f, "WIND", "a section that this program has never heard of");
	datastream size; // Prepare a section with several values in memory.
	size << 200 << 150;
	write_section(f, "SIZE", size.str());
	f.close();

	if (!f.open("forest.map", "r") or f.read(4) != "MAPS") return;
	while (true) {
		string name = f.read(4);
		if (name.length() < 4) break; // The end of the file.
		uint length = f.read_uint();
		if (f.fail or length > f.available) {
			println("This map is damaged.");
			break;
		}
		if (name == "NAME") println("Name:", f.read(length));
		else if (name == "SIZE") {
			datastream values(f.read(length));
			int width = values.read_int();
			int height = values.read_int();
			println("Size:", width, "by", height);
		} else {
			println("Skipping", length, "bytes of", name);
			f.seek_relative(length);
		}
	}
	f.close();
	file_delete("forest.map");
}
```

The comparison of length with available is the check that matters here. It guarantees that the section is really in the file before you read or skip it. One detail: `read(0)` doesn't read nothing, it reads everything that is left. If a section can be empty, handle a length of 0 separately.

This is how many well-known formats are made, WAV among them. If you read one of these, look up its byte order too. A number of several bytes can begin with its small end or with its big end. WAV uses the first, which is also what NVGT does by default. PNG and most network protocols use the second, so pass STREAM_BYTE_ORDER_BIG_ENDIAN as the last argument when you open the file.

## Moving around in a file

A stream remembers where it is, and each read or write continues from there. The pos property tells you the position in bytes from the beginning. The seek function changes it, seek_relative moves from the current place, and `seek_end()` goes to the end.

Moving makes it possible to read one small piece of a big file without reading the rest. Suppose that your game has ten thousand descriptions of places. Loading them all to speak one of them would be a waste. If every record has the same size, the position of a record is a multiplication. If the sizes differ, as with texts, write an index: a list of positions at the beginning.

```nvgt
#pragma console

bool write_book(const string&in filename, const string[]&in texts) {
	file f;
	if (!f.open(filename, "w")) return false;
	f.write_uint(texts.length());
	uint64 position = 4 + 8 * uint64(texts.length()); // The first text comes after the count and the index.
	for (uint i = 0; i < texts.length(); i++) {
		f.write_uint64(position);
		position += 4 + texts[i].length();
	}
	for (uint i = 0; i < texts.length(); i++) {
		f.write_uint(texts[i].length());
		f.write(texts[i]);
	}
	f.flush();
	return f.good;
}

string read_page(file@ f, uint number) {
	f.seek(0);
	uint count = f.read_uint();
	if (number >= count) return "";
	f.seek(4 + 8 * uint64(number)); // Go to the entry of the index.
	f.seek(f.read_uint64()); // Go to the text itself.
	uint length = f.read_uint();
	if (f.fail or length == 0 or length > f.available) return "";
	return f.read(length);
}

void main() {
	string[] texts;
	for (uint i = 0; i < 10000; i++) texts.insert_last("You are in room " + i + ".");
	if (!write_book("rooms.dat", texts)) return;
	file f("rooms.dat", "r");
	println(read_page(f, 7331)); // You are in room 7331.
	println(read_page(f, 3)); // You are in room 3.
	f.close();
	file_delete("rooms.dat");
}
```

You can also change a value in the middle of a file. Open it with "r+", seek and write. The new bytes replace the old ones, and nothing moves. This only works if the new value has exactly the same size, so it suits fixed values such as an int. There is no way to insert or remove bytes in the middle of a file. To do that, write a new file.

```nvgt
#pragma console

void main() {
	file f;
	if (!f.open("doors.dat", "w")) return;
	for (int i = 0; i < 100; i++) f.write_uint8(0); // 100 closed doors, one byte for each.
	f.close();
	if (!f.open("doors.dat", "r+")) return;
	f.seek(42);
	f.write_uint8(1); // Open door 42, and only this one.
	f.seek(41); // Always seek between writing and reading.
	println(f.read_uint8(), f.read_uint8(), f.read_uint8()); // 0 1 0
	println(f.size, "bytes, as before");
	f.close();
	file_delete("doors.dat");
}
```

After you reached the end of a stream, eof and fail are true and nothing more can be read. A seek clears them, so you can go back and read again.

## Streams that are not files

All of the functions that you have used belong to the datastream class, and file is only one kind of it. The plain datastream keeps its data in memory. You already met it in the map above, where it prepared a section. Its str function gives everything that was written.

The interest is that a function which receives a `datastream@` doesn't have to know what it is connected to. The following function copies any stream to any other. You will use it again several times on this page.

```nvgt
#pragma console

// Copies everything that is left in a stream to another. Returns the number of bytes.
uint64 copy_stream(datastream@ input, datastream@ output) {
	uint64 total = 0;
	while (true) {
		string piece = input.read(65536);
		if (piece.empty()) break;
		output.write(piece);
		total += piece.length();
	}
	return total;
}

void main() {
	pack_file p;
	if (!p.create("example.pack")) return;
	p.add_memory("story.txt", "Once upon a time, in a pack...");
	p.close();
	if (!p.open("example.pack")) return;

	datastream memory;
	copy_stream(p.get_file("story.txt"), memory); // From a pack to memory.
	println(memory.str());
	memory.seek(0);
	file f("story.txt", "w");
	println(copy_stream(memory, f), "bytes"); // From memory to a file.
	f.close();
	p.close();
	file_delete("story.txt");
	file_delete("example.pack");
}
```

A datastream has separate positions for reading and writing. After a call to write, the read position follows, so call `seek(0)` before you read what you wrote. The page of the sync_rw_cursors property shows how to change this to use a datastream as a queue.

Memory is also a good place to prepare a file completely before you touch the disk. If something goes wrong while you collect the data, the old file is still intact.

## Chains: streams connected to streams

Some streams don't store anything. They transform what passes through them and hand it to another stream. An encoder writes hexadecimal or base64, a compressor makes the data smaller, a counter counts lines. As each of them is a stream itself, they can be connected one after the other like pipes.

There are two families. Writers receive what you write, transform it and write it to the next stream. Readers do the opposite: when you read from them, they read from the stream behind them. For each transformation, one undoes the other, for example deflating_writer to compress and inflating_reader to decompress.

```nvgt
#pragma console

void main() {
	// Writing: your text goes to the counter, then the compressor, then the file.
	file f;
	if (!f.open("map.z", "w")) return;
	deflating_writer compressor(f);
	counting_writer counter(compressor);
	for (int y = 0; y < 200; y++) counter.write(string("grass ") * 50 + "\n");
	println(counter.chars, "bytes in", counter.lines, "lines were written."); // 60200 bytes in 200 lines.
	counter.close_all(); // Closes the counter, the compressor and the file, in this order.
	println("The file has", file_get_size("map.z"), "bytes.");

	// Reading: the same chain in the other direction.
	if (!f.open("map.z", "r")) return;
	inflating_reader reader(f);
	println("First line:", reader.read_line().substr(0, 17));
	reader.close_all();
	file_delete("map.z");
}
```

The compressed file is about two hundred times smaller here, because grass repeated ten thousand times has little to say. Real maps and texts often shrink to a third or less. Sounds in OGG or MP3 hardly shrink at all, since they are compressed already.

Three rules will save you hours:

* Close the chain, beginning with the stream that you write to. A compressor and an encoder keep the last bytes until they know that nothing follows. If you close the file first, its end is missing. close_all does it in the right order.
* When you write, the last thing you create is the first that receives your data. To compress and then encode, connect the encoder to the file, and the compressor to the encoder. If you encrypt as well, compress first and encrypt afterwards: encrypted data looks random and can't be compressed.
* These streams have no position, so seek doesn't work and write returns 0 even when all is well. Look at their good property.

If the stream that you connect can't be used, for example a file that could not be opened, the constructor throws an exception. That is why the program opens the file and checks it first.

A stream can also feed several others. A duplicating_writer sends what it receives to all the streams that you add, for example to a file and to memory. The Streams section of the reference has a page for each class.

### Encoding is for transport

Hexadecimal, base32 and base64 turn any bytes into printable characters. You need them when binary data must travel through something made for text: an email, the clipboard, a JSON file. They make the data bigger, by a third for base64 and by two for hexadecimal, and they protect nothing, since anyone can decode them. For short strings, functions such as string_base64_encode and string_to_hex are easier than streams.

### Reading a gzip file

Files with the extension .gz are compressed in the gzip format, which NVGT reads and writes. Pass COMPRESSION_METHOD_GZIP as the second argument: `inflating_reader reader(f, COMPRESSION_METHOD_GZIP);`. Such a file holds one single file, without a list of names.

NVGT has no built-in support for ZIP, 7z or RAR archives. To ship many files as one, use a pack. The pack_file class creates and reads them, sounds load directly from them, and get_file gives you a stream as in the example above. If players should install new levels from a ZIP archive, ask them to extract it into a folder, or convert it to a pack before you publish it.

## Hashes: is this the right file?

A hash is a fingerprint of data. string_hash_sha256 turns any string into 64 characters, and the smallest change gives a completely different result. With it, you can check that a download is complete, find sounds that are present twice, or see which files changed since the last version.

For a file that fits in memory, one line is enough: `string_hash_sha256(file_get_contents("sounds.dat"))`. It gives the same result as other programs that compute SHA-256.

NVGT has no stream that computes a hash while the data goes by. If a file is too big for memory, you can chain the hashes of its pieces. Each step hashes the previous result together with the next piece, so the final result depends on every byte and on their order.

```nvgt
#pragma console

// A fingerprint of a file of any size. This is not the ordinary SHA-256 of the file, so only compare it with results of this function.
string file_fingerprint(const string&in filename) {
	file f;
	if (!f.open(filename, "r")) return "";
	string result = string_hash_sha256("" + f.size, true);
	while (true) {
		string piece = f.read(1048576); // One megabyte at a time.
		if (piece.empty()) break;
		result = string_hash_sha256(result + piece, true);
	}
	f.close();
	return string_to_hex(result);
}

void main() {
	file_put_contents("a.bin", string("sound data ") * 300000);
	file_copy("a.bin", "b.bin", true);
	println("Identical:", file_fingerprint("a.bin") == file_fingerprint("b.bin")); // true
	file_put_contents("b.bin", "!", true); // Add a single byte.
	println("Identical:", file_fingerprint("a.bin") == file_fingerprint("b.bin")); // false
	file_delete("a.bin");
	file_delete("b.bin");
}
```

The size of the pieces is a part of the recipe. If you change it later, all the results change.

A hash tells you that two files are equal. It doesn't tell you who made them. If the hash travels next to the file, whoever replaces one can replace the other. Take the expected hash from a place that you trust, or sign the file. The page Registration Keys and Protecting a Game explains signatures.

## Encryption

For anything that fits in memory, call string_encrypt_authenticated and write the result. It hides the data, notices any change, and makes passwords hard to guess. It is the right choice for saved games and small files, and the Pack Files and Security Tutorial introduces it.

For large files, there is a pair of streams, asset_encryptor and asset_decryptor. They work like the other chains, but they need a strong key, because they turn it into the key of the cipher in one quick step. If the key is a password that a person types, pass it through password_derive_key first. That function needs a salt, some random bytes that are not secret and that you store at the beginning of the file.

```nvgt
#pragma console

const uint SALT_SIZE = 16;

bool write_encrypted(const string&in filename, const string&in password, const string&in text) {
	file f;
	string salt = random_bytes(SALT_SIZE);
	if (salt.length() != SALT_SIZE or !f.open(filename, "w")) return false;
	f.write(salt); // Not encrypted, since we need it to compute the key again.
	deflating_writer output(asset_encryptor(f, password_derive_key(password, salt)));
	output.write(text); // Compressed first, then encrypted.
	bool success = output.good;
	output.close_all();
	return success;
}

bool read_encrypted(const string&in filename, const string&in password, string&out text) {
	text = "";
	file f;
	if (!f.open(filename, "r")) return false;
	string salt = f.read(SALT_SIZE);
	if (salt.length() != SALT_SIZE) return false;
	try {
		inflating_reader input(asset_decryptor(f, password_derive_key(password, salt)));
		string result = input.read();
		if (input.bad) return false; // The data is damaged.
		text = result;
		return true;
	} catch {
		return false; // The password is wrong.
	}
}

void main() {
	write_encrypted("diary.dat", "correct horse", "Today I found the hidden cave.");
	string text;
	println("Wrong password:", read_encrypted("diary.dat", "wrong horse", text)); // false
	println("Right password:", read_encrypted("diary.dat", "correct horse", text), text);
	file_delete("diary.dat");
}
```

The decryptor recognizes a wrong key immediately and throws an exception. It doesn't notice bytes that were changed further on, however. Here the compressor contains a checksum that reveals accidents, but a person who wants to modify the file on purpose is another matter. For that, you need the authenticated functions or a signature.

A key that is written in your game can be found in your game. That is not a reason to give up on encryption, but you should know what you get. The page on registration keys says it in detail.

## Large files and a copy with progress

file_copy copies a file in one call, and for small files there is nothing better. But the game does nothing else until the copy is finished. With two gigabytes of sounds, the window stops answering, the music stops, and the player hears nothing at all. For somebody who can't see a progress bar, silence is the worst possible message.

The solution is to copy a small piece in each iteration of the main loop. The class below holds the state of the copy between two pieces. It also has two habits of careful programs. It writes to a temporary name, so that nobody mistakes half a file for a complete one, and it gives the file its real name only when everything has been checked.

```nvgt
#pragma console

class copy_job {
	string error; // Empty as long as all is well.
	bool finished = false; // True after success, failure or cancellation.
	private file input, output;
	private string destination, temporary;
	private uint64 total = 0, done = 0;

	copy_job(const string&in source, const string&in destination) {
		this.destination = destination;
		temporary = destination + ".part";
		if (file_exists(destination)) stop("The destination exists already.");
		else if (!input.open(source, "r")) stop("The source can't be read.");
		else if (!output.open(temporary, "w")) stop("The destination can't be written.");
		else total = input.size;
	}
	int percent { get const { return total == 0 ? 100 : int(done * 100 / total); } }

	// Copies one piece. Call this in your loop until finished is true.
	void step(uint piece_size = 262144) {
		if (finished) return;
		string piece = input.read(piece_size);
		if (!piece.empty()) {
			if (output.write(piece) != piece.length()) stop("Writing failed. Is the disk full?");
			else done += piece.length();
			return;
		}
		// Nothing is left to read.
		output.close();
		input.close();
		if (file_get_size(temporary) != int64(total)) stop("The copy is incomplete.");
		else if (!file_move(temporary, destination)) stop("The copy could not be renamed.");
		else finished = true;
	}
	void cancel() { if (!finished) stop("Cancelled."); }

	private void stop(const string&in reason) {
		error = reason;
		finished = true;
		input.close();
		if (output.active) {
			output.close();
			file_delete(temporary); // Leave nothing behind.
		}
	}
}

void main() {
	file_put_contents("big.bin", string("0123456789abcdef") * 131072); // 2 megabytes.
	copy_job job("big.bin", "copy.bin");
	int announced = 0;
	while (!job.finished) {
		wait(5); // Your game goes on here: music, keys, messages.
		job.step();
		if (job.percent >= announced + 25) {
			announced = job.percent / 25 * 25;
			println(announced, "percent");
		}
	}
	println(job.error.empty() ? "The copy is complete." : job.error);
	copy_job again("big.bin", "copy.bin");
	println(again.error); // The destination exists already.
	file_delete("big.bin");
	file_delete("copy.bin");
}
```

In a game, call speak instead of println. Announce steps of 10 or 25 percent, not each percent, or the screen reader never stops talking. Let the player press a key to hear the present value, and Escape to cancel, which calls the cancel method. A soft tone that rises with the percentage also works well.

A piece of 64 to 256 kilobytes is a good size. With tiny pieces, much time goes into the calls, and with huge ones, each step takes so long that the game stutters. The wait between two pieces also limits the speed: with 256 kilobytes and 5 milliseconds, this copy can't go beyond about 50 megabytes per second. If that is too slow, call step several times in each iteration, or do the work in a thread, which the Concurrency Tutorial explains.

The same pattern suits every long operation on files: checking them, encrypting them, or adding hundreds of sounds to a pack.

## Folders

directory_create creates a folder, with all the missing ones on the way, and returns true if it exists already. So you can call it each time without checking.

Two functions list what a folder contains. find_files returns the files, and find_directories the folders. They return names without the path, and they don't look into the folders inside. To visit a whole tree, use a function that calls itself:

```nvgt
#pragma console

// Adds the path of each file in a folder, and in the folders inside it, to a list.
void list_tree(const string&in folder, string[]@ results) {
	string[]@ files = find_files(folder + "/*");
	files.sort_ascending();
	for (uint i = 0; i < files.length(); i++) results.insert_last(folder + "/" + files[i]);
	string[]@ folders = find_directories(folder + "/*");
	folders.sort_ascending();
	for (uint i = 0; i < folders.length(); i++) list_tree(folder + "/" + folders[i], results);
}

void main() {
	directory_create("tree_example/steps/grass");
	directory_create("tree_example/monsters");
	file_put_contents("tree_example/readme.txt", "hello");
	file_put_contents("tree_example/steps/grass/1.ogg", "not a real sound");
	file_put_contents("tree_example/monsters/wolf.ogg", "not a real sound either");
	string[] all;
	list_tree("tree_example", all);
	int64 bytes = 0;
	for (uint i = 0; i < all.length(); i++) {
		bytes += file_get_size(all[i]);
		if (fnmatch(all[i].lower(), "*.ogg")) println("Sound:", all[i]);
		else println("Other:", all[i]);
	}
	println(all.length(), "files,", bytes, "bytes");

	// glob accepts wildcards in the names of folders too, and returns paths.
	string[]@ found = glob("tree_example/*/*.ogg");
	println(found.length(), "sound one level down"); // 1, the wolf.
	directory_delete("tree_example");
}
```

Things that surprise people:

* The order of the results is not guaranteed. Sort them if it matters, for example if your game picks sounds by number.
* Windows doesn't distinguish uppercase and lowercase in the names of files, Linux and Android do. A game that loads `Door.ogg` as `door.ogg` works for you and fails for them. Use lowercase names everywhere, and you never have to think about it.
* On Windows, find_files with a pattern such as `*.ogg` can also find a file that ends with `.oggs`, because of the short names that Windows keeps for old programs. If this could matter, check the end of each name yourself with ends_with.
* directory_delete deletes a folder with everything in it, without a question and without the recycle bin. Pass false as the second argument if the folder should be empty. Never build the path that you give it from something the player typed.

### Paths and names from the player

Write paths with a slash. It works on every system, while the backslash only works on Windows. To take a path apart or to put it together, spec::path saves you from counting slashes: `spec::path("levels/cave.map").basename` is `cave`, and `spec::path(folder) / "cave.map"` joins the two.

If the player chooses the name of a file, don't use it as it is. The name `../../something` leads out of your folder, `a:b` is not allowed on Windows, and so on. Accept letters, digits, spaces, hyphens and underscores, and refuse the rest:

```nvgt
#pragma console

bool is_safe_name(const string&in name) {
	if (name.empty() or name.length() > 50 or name.starts_with(" ") or name.ends_with(" ")) return false;
	const string allowed = "abcdefghijklmnopqrstuvwxyz0123456789 _-";
	string lower = name.lower();
	for (uint i = 0; i < lower.length(); i++) {
		if (allowed.find(lower[i]) < 0) return false;
	}
	string[] reserved = {"con", "prn", "aux", "nul", "com1", "com2", "com3", "com4", "lpt1", "lpt2", "lpt3"}; // Windows keeps these for devices.
	return reserved.find(lower) < 0;
}

void main() {
	string[] names = {"My castle", "../../system", "nul", "level-2", ""};
	for (uint i = 0; i < names.length(); i++) println("\"" + names[i] + "\"", is_safe_name(names[i]) ? "can be used" : "is refused");
}
```

Be even more careful with names that arrive through the network or in a downloaded list.

## Where the files of the player belong

While you develop, files next to your script are practical. For a finished game, that is the wrong place. On Windows, a program in Program Files can't write there, and on macOS the game may be on a disk image that can't be written at all. When the player updates your game by replacing its folder, everything they saved would vanish.

Ask NVGT for the right folder. `DIRECTORY_PREFERENCES("My company", "My game")` returns it, with a separator at the end, and creates it if necessary. This is where it is on each system:

* Windows: AppData\Roaming in the folder of the user, then the company and the game.
* macOS: Library/Application Support in the folder of the user.
* Linux: usually .local/share in the folder of the user.
* Android: the private storage of the app. It disappears when the app is removed.

```nvgt
#pragma console

string data_folder() {
	string folder = DIRECTORY_PREFERENCES("", "NVGT streams example");
	if (folder.empty()) return "";
	directory_create(folder + "levels"); // A folder for the levels that the player makes.
	return folder;
}

void main() {
	string folder = data_folder();
	if (folder.empty()) {
		println("There is nowhere to store the files.");
		return;
	}
	println("Files are stored in", folder);
	file_put_contents(folder + "levels/first.txt", "a small castle");
	println(find_files(folder + "levels/*").length(), "level");
	directory_delete(folder); // Only because this is an example.
}
```

The first name is that of your company, or your own, and can be empty as in the program. Choose the two names once and never change them, or your players will lose their games. Two other places are useful:

* `DIRECTORY_TEMP`, for files that you need for a moment. The system may delete them at any time.
* `DIRECTORY_LOCAL_APPDATA`, for big files that can be made again, such as a cache of downloaded sounds.

Files that come with your game, such as its sounds, stay next to the program or inside it. Only read them. Add a menu item that tells the player where the saved games are, since people want to back them up, and the folder isn't easy to find.

## Replacing a file safely

If the power goes out while you write over a saved game, the old one is erased and the new one is not complete. So write the new data to another file, check it, and only then exchange the two. file_move refuses to replace a file, so the old one has to be moved out of the way first, which gives you a backup for free:

```nvgt
#pragma console

bool replace_file(const string&in filename, const string&in contents) {
	string temporary = filename + ".tmp", backup = filename + ".bak";
	if (!file_put_contents(temporary, contents) or file_get_contents(temporary) != contents) {
		file_delete(temporary);
		return false; // The previous file has not been touched.
	}
	if (file_exists(filename)) {
		if (file_exists(backup) and !file_delete(backup)) return false;
		if (!file_move(filename, backup)) return false;
	}
	return file_move(temporary, filename);
}

string read_file_or_backup(const string&in filename) {
	if (file_exists(filename)) return file_get_contents(filename);
	return file_get_contents(filename + ".bak"); // Empty if there is no backup either.
}

void main() {
	replace_file("options.txt", "volume=80");
	replace_file("options.txt", "volume=60");
	println("Now:", read_file_or_backup("options.txt")); // volume=60
	file_delete("options.txt"); // An accident.
	println("After the accident:", read_file_or_backup("options.txt")); // volume=80
	file_delete("options.txt.bak");
}
```

At every moment, at least one complete file exists. The save_game.nvgt include does this for you, and adds a checksum, versions and encryption.

## If it doesn't work

* The file is empty or its end is missing: it was not closed, or the streams of a chain were closed in the wrong order.
* You read nothing after writing to a datastream: call `seek(0)` first.
* All the values are wrong after a certain point: the types or their order differ between writing and reading.
* read_string returns nonsense: the text was written with write, so use read or read_line.
* A loop never ends: check fail or an empty result after each read, and don't rely on eof alone.
* A comparison with a line fails on Windows only: remove the carriage return with trim_whitespace.
* It works on your computer and nowhere else: look for uppercase letters in the names of files, for paths that begin with your own user folder, and for files written next to the program.
* file_delete or file_move fails on Windows: a stream still has the file open. The streams that you received from a pack count too.

## Where to go from here

* The Streams section of the reference describes every function and every kind of stream.
* The Filesystem section describes the functions for files, folders and paths.
* The Serialization Tutorial saves whole objects without thinking about bytes, and compares dictionaries, JSON and INI files.
* The Pack Files and Security Tutorial stores your sounds in a pack.
* The page Registration Keys and Protecting a Game explains signatures and what encryption can do for a game that you sell.

As an exercise, write a small program that compares two versions of your sounds folder. It lists the files that were added, removed or changed, and copies only those to a third folder. You have seen every piece that it needs: a recursive list, a fingerprint for each file, and a copy with progress.
