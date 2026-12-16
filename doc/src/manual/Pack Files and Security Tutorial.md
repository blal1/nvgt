# Pack Files and Security Tutorial

## Introduction

NVGT provides tools for bundling game assets into pack files and protecting data with encryption. This tutorial covers:

* **Pack files**: Bundle multiple files into a single archive for easier distribution and faster loading
* **AES encryption**: Protect sensitive data with industry-standard encryption
* **Stream encryption**: Encrypt files and data streams with ChaCha20
* **Asset protection**: Best practices for protecting your game's assets

These features help you organize your game's resources, protect your content from casual copying, and secure sensitive data like saved games or player information.

## Pack Files

Pack files combine multiple assets into a single archive. This has several benefits:

* **Faster loading**: One file open operation instead of hundreds
* **Easier distribution**: Fewer files to manage and ship
* **Basic protection**: Assets aren't immediately accessible to casual users
* **Optional encryption**: Can be encrypted for stronger protection

### Creating a Pack File

```nvgt
void main() {
	pack_file p;
	
	// Create a new pack file
	if (!p.create("game_data.pak")) {
		alert("Error", "Failed to create pack file");
		return;
	}
	
	// Add files from disk
	p.add_file("sounds/footstep.ogg", "footstep.ogg");
	p.add_file("sounds/door.ogg", "door.ogg");
	p.add_file("sounds/music.ogg", "music/background.ogg");
	
	// Add data directly from memory
	string level_data = "1,2,3,4,5";
	p.add_memory("levels/level1.dat", level_data);
	
	// Add from a datastream
	file f;
	if (f.open("config.txt", "rb")) {
		datastream@ stream = f;
		p.add_stream("config.txt", stream);
		f.close();
	}
	
	// Close finalizes the pack file
	p.close();
	
	alert("Success", "Pack file created!");
}
```

### Reading from a Pack File

```nvgt
void main() {
	pack_file p;
	
	// Open an existing pack
	if (!p.open("game_data.pak")) {
		alert("Error", "Failed to open pack file");
		return;
	}
	
	// Check if a file exists
	if (p.file_exists("footstep.ogg")) {
		println("Found footstep.ogg");
	}
	
	// Get file size
	int64 size = p.get_file_size("footstep.ogg");
	println("Size: " + size + " bytes");
	
	// Get a file as a datastream
	datastream@ stream = p.get_file("levels/level1.dat");
	if (@stream != null and stream.active) {
		string data = stream.read();
		println("Level data: " + data);
	}
	
	// List all files in the pack
	string[]@ files = p.list_files();
	println("Pack contains " + files.length() + " files:");
	for (uint i = 0; i < files.length(); i++) {
		println("  " + files[i]);
	}
	
	// Get file count
	uint count = p.file_count;
	
	p.close();
}
```

### Encrypted Pack Files

Pack files can be encrypted with a password:

```nvgt
void main() {
	string password = "my_secret_key_123";
	
	// Create an encrypted pack
	pack_file p;
	if (!p.create("secure_data.pak", password)) {
		alert("Error", "Failed to create encrypted pack");
		return;
	}
	
	p.add_file("secret.txt", "secret.txt");
	p.add_memory("data.bin", "sensitive information");
	p.close();
	
	// Open the encrypted pack (must provide correct password)
	pack_file reader;
	if (!reader.open("secure_data.pak", password)) {
		alert("Error", "Failed to open pack (wrong password?)");
		return;
	}
	
	// Read as normal
	datastream@ stream = reader.get_file("data.bin");
	if (@stream != null) {
		println("Data: " + stream.read());
	}
	
	reader.close();
}
```

### Using Packs with the Sound System

NVGT's sound system integrates directly with pack files:

```nvgt
void main() {
	show_window("Pack Audio Demo");
	
	// Open the pack file
	pack_file sounds_pack;
	if (!sounds_pack.open("sounds.pak")) {
		alert("Error", "Failed to open sounds pack");
		return;
	}
	
	// Load a sound from the pack
	sound s;
	if (!s.load("explosion.ogg", sounds_pack)) {
		alert("Error", "Failed to load sound from pack");
		return;
	}
	
	while (!s.load_complete) wait(5);
	
	s.play();
	
	while (s.playing) wait(5);
	
	sounds_pack.close();
}
```

### Default Sound Pack

You can set a default pack for all sound loading:

```nvgt
void main() {
	show_window("Default Pack Demo");
	
	// Open and assign to the built-in global sound_default_pack property
	pack_file p;
	p.open("sounds.pak");
	@sound_default_pack = @p;
	
	// Now sounds load from the pack automatically
	sound s;
	s.load("footstep.ogg");  // Looks in sound_default_pack first
	
	while (!s.load_complete) wait(5);
	
	// Also works with sound_play
	sound@ explosion = sound_play("explosion.ogg");
	
	wait(3000);
}
```

### Default Decryption Key

For encrypted packs, you can set a default decryption key:

```nvgt
void main() {
	show_window("Encrypted Pack Demo");
	
	// Set the built-in global decryption key property (write-only)
	string key = "my_secret_key";
	sound_default_decryption_key = key;
	
	// Pack will be decrypted automatically with the key
	pack_file p;
	p.open("encrypted_sounds.pak", key);
	@sound_default_pack = @p;
	
	// Sounds load transparently
	sound s;
	s.load("secret_sound.ogg");
	
	while (!s.load_complete) wait(5);
	
	s.play();
	wait(3000);
}
```

## AES Encryption

For encrypting arbitrary data, NVGT provides AES (Advanced Encryption Standard) functions.

### String Encryption

```nvgt
void main() {
	string key = "my_encryption_key";
	string plaintext = "This is secret data that needs protection!";
	
	// Encrypt the string
	string encrypted = string_aes_encrypt(plaintext, key);
	println("Encrypted length: " + encrypted.length() + " bytes");
	
	// Decrypt it back
	string decrypted = string_aes_decrypt(encrypted, key);
	println("Decrypted: " + decrypted);
	
	// Verify
	if (decrypted == plaintext) {
		println("Encryption/decryption successful!");
	}
	
	// Wrong key produces garbage or empty string
	string wrong = string_aes_decrypt(encrypted, "wrong_key");
	println("Wrong key result: " + wrong.length() + " bytes");
}
```

### Saving Encrypted Data

```nvgt
void main() {
	string key = "player_save_key_12345";
	
	// Game state to save
	dictionary save_data;
	save_data["player_name"] = "Hero";
	save_data["level"] = 15;
	save_data["gold"] = 5000;
	save_data["health"] = 100;
	
	// Serialize to string (simple format for example)
	string data = "";
	string[]@ keys = save_data.get_keys();
	for (uint i = 0; i < keys.length(); i++) {
		data += keys[i] + "=";
		int64 int_val;
		string str_val;
		if (save_data.get(keys[i], int_val)) {
			data += int_val;
		} else if (save_data.get(keys[i], str_val)) {
			data += str_val;
		}
		data += "\n";
	}
	
	// Encrypt and save
	string encrypted = string_aes_encrypt(data, key);
	file_put_contents("save.dat", encrypted);
	
	println("Game saved (encrypted)!");
	
	// Load and decrypt
	string loaded = file_get_contents("save.dat");
	string decrypted = string_aes_decrypt(loaded, key);
	
	println("Loaded data:");
	println(decrypted);
}
```

### Generating Random Keys

For strong encryption, use random keys:

```nvgt
void main() {
	// Generate random bytes for a key
	string random_key = random_bytes(32);  // 256-bit key
	
	println("Generated " + random_key.length() + " random bytes");
	
	// You could encode this for storage/display
	string hex_key = string_to_hex(random_key);
	println("Hex: " + hex_key);
	
	// Or use a password-based approach
	// (Note: AES functions internally hash the key, so any string works)
	string user_password = "user_chosen_password";
	string encrypted = string_aes_encrypt("data", user_password);
}
```

## Stream Encryption with ChaCha20

For streaming encryption of files or data, NVGT uses ChaCha20 (a modern stream cipher). This is what pack files use internally when encrypted.

The encryption uses ChaCha20-XChaCha20 variant with a 24-byte nonce, providing strong security while being fast enough for real-time asset loading.

### How Stream Encryption Works

1. The encryption key is derived using BLAKE2b from your password
2. A random 24-byte nonce is generated and prepended to the output
3. Data is encrypted in 64-byte blocks using the ChaCha20 stream cipher
4. A magic number is included for format validation

This happens automatically when you use encrypted pack files, but understanding it helps with debugging and security decisions.

## Best Practices for Asset Protection

### Understanding the Threat Model

Before implementing protection, understand what you're protecting against:

1. **Casual users**: Just want to peek at files. Pack files without encryption stop them.
2. **Curious users**: Will try basic tools. Encryption stops them.
3. **Determined users**: Will reverse engineer your game. No protection is absolute.

### Layered Protection

Use multiple layers of protection:

```nvgt
void main() {
	// 1. Put assets in an encrypted pack
	pack_file p;
	p.create("assets.pak", "encryption_key_1");
	p.add_file("sounds/secret.ogg", "secret.ogg");
	p.close();
	
	// 2. Encrypt the pack file itself with a different key
	string pack_data = file_get_contents("assets.pak");
	string double_encrypted = string_aes_encrypt(pack_data, "encryption_key_2");
	file_put_contents("assets.bin", double_encrypted);
	
	// 3. Rename to obscure the purpose
	// (In practice, do this during your build process)
}
```

### Key Management

**Never hardcode keys in obvious ways:**

```nvgt
// BAD - Easy to find in the binary
string key = "my_secret_key";

// BETTER - Build the key at runtime
string get_key() {
	string parts = "my_" + "secret_" + "key";
	return parts;
}

// EVEN BETTER - Derive from multiple sources
string get_key() {
	string base = "partial_key";
	// Mix with something that varies
	string salt = SCRIPT_NAME;  // Or other runtime values
	return base + "_" + string_hash(salt);
}
```

### Embedding Packs in Executables

When you compile your NVGT game, packs can be embedded in the executable. The sound system automatically checks for embedded packs.

```nvgt
void main() {
	show_window("Embedded Pack");
	
	// If the pack was embedded during compilation,
	// it's automatically available
	pack_file p;
	
	// Open with empty filename to access embedded pack
	// The offset and size are determined at compile time
	if (p.open("")) {
		println("Found embedded pack with " + p.file_count + " files");
	}
	
	// Sounds can load from it transparently
	sound s;
	s.load("embedded_sound.ogg", p);
}
```

### Protecting Saved Games

Encrypt saved games to prevent cheating:

```nvgt
class game_save {
	string player_name;
	int level;
	int gold;
	int64 play_time;
	
	string serialize() {
		// Simple format - in production, use proper serialization
		return player_name + "|" + level + "|" + gold + "|" + play_time;
	}
	
	bool deserialize(const string&in data) {
		string[]@ parts = data.split("|");
		if (parts.length() != 4) return false;
		player_name = parts[0];
		level = parse_int(parts[1]);
		gold = parse_int(parts[2]);
		play_time = parse_int(parts[3]);
		return true;
	}
}

string save_game(game_save@ save, const string&in key) {
	string data = save.serialize();
	
	// Add a checksum to detect tampering
	string checksum = string_hash(data, "sha256");
	data = checksum.substr(0, 16) + data;
	
	return string_aes_encrypt(data, key);
}

bool load_game(game_save@ save, const string&in encrypted, const string&in key) {
	string data = string_aes_decrypt(encrypted, key);
	if (data.empty()) return false;  // Decryption failed
	
	// Verify checksum
	if (data.length() < 16) return false;
	string stored_checksum = data.substr(0, 16);
	string actual_data = data.substr(16);
	string computed_checksum = string_hash(actual_data, "sha256").substr(0, 16);
	
	if (stored_checksum != computed_checksum) {
		println("Save file has been tampered with!");
		return false;
	}
	
	return save.deserialize(actual_data);
}
```

## Complete Example: Asset Manager

Here's a complete asset management system using pack files and encryption:

```nvgt
#include "speech.nvgt"

class asset_manager {
	pack_file main_pack;
	pack_file music_pack;
	string encryption_key;
	dictionary loaded_sounds;
	
	bool initialize(const string&in key) {
		encryption_key = key;
		
		// Open main asset pack
		if (!main_pack.open("assets.pak", key)) {
			println("Failed to open assets.pak");
			return false;
		}
		
		// Open music pack (might be separate for easier updates)
		if (!music_pack.open("music.pak", key)) {
			println("Failed to open music.pak");
			// Non-fatal, music is optional
		}
		
		return true;
	}
	
	sound@ get_sound(const string&in name) {
		// Check if already loaded
		sound@ cached;
		if (loaded_sounds.get(name, @cached)) {
			if (@cached != null) {
				// Return a copy that shares the loaded data
				sound@ copy = sound();
				copy.load(name, main_pack);
				return copy;
			}
		}
		
		// Load new sound
		sound@ s = sound();
		if (!s.load(name, main_pack)) {
			println("Failed to load sound: " + name);
			return null;
		}
		
		// Cache it
		loaded_sounds.set(name, @s);
		
		return s;
	}
	
	sound@ play_sound(const string&in name) {
		sound@ s = get_sound(name);
		if (@s == null) return null;
		
		while (!s.load_complete) wait(1);
		s.play();
		return s;
	}
	
	sound@ play_music(const string&in name, bool loop = true) {
		if (!music_pack.active) return null;
		
		sound@ s = sound();
		if (!s.stream(name, music_pack)) {
			println("Failed to stream music: " + name);
			return null;
		}
		
		while (!s.load_complete) wait(1);
		if (loop) s.play_looped();
		else s.play();
		
		return s;
	}
	
	string load_text(const string&in name) {
		datastream@ stream = main_pack.get_file(name);
		if (@stream == null or !stream.active) {
			return "";
		}
		return stream.read();
	}
	
	void shutdown() {
		loaded_sounds.delete_all();
		main_pack.close();
		music_pack.close();
	}
}

// Global asset manager
asset_manager assets;

void main() {
	show_window("Asset Manager Demo");
	
	// Initialize with encryption key
	if (!assets.initialize("my_game_key_2024")) {
		alert("Error", "Failed to initialize assets");
		return;
	}
	
	speak("Assets loaded. Press space to play sound, M for music.");
	
	sound@ current_music;
	
	while (true) {
		wait(5);
		
		if (key_pressed(KEY_SPACE)) {
			assets.play_sound("click.ogg");
		}
		
		if (key_pressed(KEY_M)) {
			if (@current_music != null and current_music.playing) {
				current_music.stop();
				@current_music = null;
				speak("Music stopped");
			} else {
				@current_music = assets.play_music("background.ogg");
				if (@current_music != null) {
					speak("Playing music");
				}
			}
		}
		
		if (key_pressed(KEY_ESCAPE)) break;
	}
	
	assets.shutdown();
}
```

## Security Considerations

### What Encryption Protects

* Data at rest (files on disk)
* Casual inspection of assets
* Simple extraction tools
* Automated asset rippers

### What Encryption Doesn't Protect

* Memory inspection while the game runs
* Debuggers and reverse engineering tools
* Screen/audio capture
* Determined attackers with time and skill

### Recommendations

1. **Don't over-engineer**: Basic encryption stops most casual copying.
2. **Consider your audience**: Audio game players generally aren't trying to steal assets.
3. **Focus on user experience**: Don't let protection schemes hurt legitimate players.
4. **Legal protection matters**: Copyright and licenses provide more real protection than encryption.
5. **Keep keys safe**: Don't put encryption keys in CLAUDE.md files, READMEs, or public repositories!

## Conclusion

NVGT's pack file and encryption features provide practical tools for organizing and protecting your game assets. Use pack files to streamline distribution and loading, add encryption for sensitive data, and remember that protection is about raising the barrier, not creating an impenetrable fortress.

For most games, encrypted pack files provide sufficient protection while keeping the development and distribution process simple. Focus your energy on making a great game rather than elaborate protection schemes.

For more details on specific classes and methods, consult the reference documentation for `pack_file`, `string_aes_encrypt`, `string_aes_decrypt`, and related functions.
