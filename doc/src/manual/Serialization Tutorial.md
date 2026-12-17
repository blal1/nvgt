# Serialization Tutorial

Serialization is the process of converting data structures in your game—such as player statistics, inventory items, and world state—into a format that can be saved to disk and later restored. This tutorial covers the various serialization options available in NVGT, from simple key-value storage to complex nested data structures.

## Why Serialization Matters

Every game that tracks progress needs to save and load data. Consider what you might need to persist:

* Player position, health, and inventory
* Game settings and preferences
* High scores and achievements
* Level progress and unlocked content
* Multiplayer state synchronization

NVGT provides several approaches to serialization, each suited to different needs.

## Dictionary Serialization

The simplest and most flexible way to save game data in NVGT is using the `dictionary` class with its built-in `serialize()` method.

### Basic Usage

```NVGT
void save_game() {
    dictionary save_data;
    
    // Store various types of data
    save_data["player_name"] = "Hero";
    save_data["health"] = 100;
    save_data["score"] = 50000;
    save_data["alive"] = true;
    save_data["play_time"] = 3600.5;
    
    // Serialize to a string
    string data = save_data.serialize();
    
    // Write to file
    file f;
    f.open("savegame.dat", "wb");
    f.write(data);
    f.close();
}

void load_game() {
    // Read from file
    file f;
    f.open("savegame.dat", "rb");
    string data = f.read();
    f.close();
    
    // Deserialize back to dictionary
    dictionary@ save_data = deserialize(data);
    
    if (save_data is null) {
        alert("Error", "Failed to load save data!");
        return;
    }
    
    // Retrieve values
    string player_name;
    int health, score;
    bool alive;
    double play_time;
    
    save_data.get("player_name", player_name);
    save_data.get("health", health);
    save_data.get("score", score);
    save_data.get("alive", alive);
    save_data.get("play_time", play_time);
}
```

### Supported Types

The serialization system supports:

* **Primitives**: `bool`, `int8`-`int64`, `uint8`-`uint64`, `float`, `double`
* **Strings**: Full Unicode support
* **Dictionaries**: Can be nested
* **Arrays**: Of any supported type
* **Vectors**: The `vector` type (3D coordinates)
* **JSON objects and arrays**: `json_object`, `json_array`
* **Custom classes**: With proper serialization support (see below)

### Nested Data

Dictionaries can contain other dictionaries and arrays:

```NVGT
void save_complex_data() {
    // Player inventory as an array of dictionaries
    dictionary[] inventory;
    
    dictionary sword;
    sword["name"] = "Iron Sword";
    sword["damage"] = 15;
    sword["weight"] = 5.5;
    inventory.insert_last(sword);
    
    dictionary shield;
    shield["name"] = "Wooden Shield";
    shield["defense"] = 10;
    shield["weight"] = 3.0;
    inventory.insert_last(shield);
    
    // Player stats
    dictionary stats;
    stats["strength"] = 12;
    stats["dexterity"] = 14;
    stats["intelligence"] = 10;
    
    // Main save data
    dictionary save_data;
    save_data["player_name"] = "Hero";
    save_data["level"] = 5;
    save_data["inventory"] = inventory;
    save_data["stats"] = stats;
    save_data["position"] = vector(100.5, 50.0, 0.0);
    
    // All nested data is serialized automatically
    string data = save_data.serialize();
    
    // Save to file...
}

void load_complex_data() {
    // Read and deserialize...
    dictionary@ save_data = deserialize(file_contents);
    
    // Retrieve nested dictionary
    dictionary@ stats;
    save_data.get("stats", @stats);
    
    int strength;
    stats.get("strength", strength);
    
    // Retrieve array of dictionaries
    dictionary[]@ inventory;
    save_data.get("inventory", @inventory);
    
    for (uint i = 0; i < inventory.length(); i++) {
        string item_name;
        inventory[i].get("name", item_name);
        // Process each item...
    }
    
    // Retrieve vector
    vector pos;
    save_data.get("position", pos);
}
```

### Serializing Custom Classes

Your own classes can support serialization by implementing two special methods:

1. A constructor that takes a `dictionary@` parameter
2. An `opCast` method that returns `dictionary@`

```NVGT
class Player {
    string name;
    int health;
    int max_health;
    int level;
    int experience;
    vector position;
    
    // Normal constructor
    Player() {
        name = "New Player";
        health = 100;
        max_health = 100;
        level = 1;
        experience = 0;
        position = vector(0, 0, 0);
    }
    
    // Deserialization constructor
    Player(dictionary@ data) {
        data.get("name", name);
        data.get("health", health);
        data.get("max_health", max_health);
        data.get("level", level);
        data.get("experience", experience);
        data.get("position", position);
    }
    
    // Serialization method
    dictionary@ opCast() {
        dictionary d;
        d["name"] = name;
        d["health"] = health;
        d["max_health"] = max_health;
        d["level"] = level;
        d["experience"] = experience;
        d["position"] = position;
        return d;
    }
}

void main() {
    // Create and configure player
    Player hero;
    hero.name = "Champion";
    hero.level = 10;
    hero.position = vector(500, 300, 0);
    
    // Serialize including the custom class
    dictionary save_data;
    save_data["player"] = @hero;
    
    string data = save_data.serialize();
    
    // Later, deserialize
    dictionary@ loaded = deserialize(data);
    
    // Retrieve the player object
    Player@ loaded_player = cast<Player@>(loaded["player"]);
    
    if (loaded_player !is null) {
        alert("Loaded", "Welcome back, " + loaded_player.name + "!");
    }
}
```

## JSON Serialization

For human-readable save files or web API communication, NVGT provides JSON support through `json_object` and `json_array` classes.

### Creating JSON Objects

```NVGT
void save_as_json() {
    json_object player;
    player["name"] = "Hero";
    player["health"] = 100;
    player["alive"] = true;
    
    // Nested object
    json_object stats;
    stats["strength"] = 15;
    stats["dexterity"] = 12;
    player["stats"] = stats;
    
    // Array
    json_array inventory;
    inventory.push("Sword");
    inventory.push("Shield");
    inventory.push("Potion");
    player["inventory"] = inventory;
    
    // Convert to string
    string json_text = player.stringify();
    
    // Pretty-print with indentation
    string pretty = player.stringify(true);
    
    // Write to file
    file f;
    f.open("save.json", "w");
    f.write(pretty);
    f.close();
}
```

### Parsing JSON

```NVGT
void load_from_json() {
    // Read file
    file f;
    f.open("save.json", "r");
    string json_text = f.read();
    f.close();
    
    // Parse JSON
    json_object@ data = parse_json(json_text);
    
    if (data is null) {
        alert("Error", "Failed to parse JSON!");
        return;
    }
    
    // Access values
    string name = data["name"];
    int health = data["health"];
    bool alive = data["alive"];
    
    // Access nested object
    json_object@ stats = data["stats"];
    int strength = stats["strength"];
    
    // Access array
    json_array@ inventory = data["inventory"];
    for (uint i = 0; i < inventory.size(); i++) {
        string item = inventory[i];
    }
}
```

### JSON vs Dictionary Serialization

| Feature | Dictionary Serialize | JSON |
|---------|---------------------|------|
| Human readable | No (binary) | Yes |
| File size | Smaller | Larger |
| Speed | Faster | Slower |
| Web compatibility | No | Yes |
| Custom classes | Automatic | Manual |

Use dictionary serialization for game saves; use JSON for configuration files, debugging, or web communication.

## INI File Support

NVGT includes the `ini.nvgt` include file for reading and writing INI-format configuration files:

```NVGT
#include "ini.nvgt"

void save_config() {
    ini config;
    
    // Set values in sections
    config.set_string("audio", "volume", "80");
    config.set_string("audio", "music_enabled", "true");
    config.set_string("video", "fullscreen", "false");
    config.set_string("video", "resolution", "1920x1080");
    config.set_string("controls", "jump_key", "space");
    
    // Save to file
    config.save("config.ini");
}

void load_config() {
    ini config;
    
    if (!config.load("config.ini")) {
        alert("Warning", "Config file not found, using defaults.");
        return;
    }
    
    // Read values with defaults
    string volume = config.get_string("audio", "volume", "100");
    string music = config.get_string("audio", "music_enabled", "true");
    
    int vol = parse_int(volume);
    bool music_on = (music == "true");
}
```

INI files look like this:
```ini
[audio]
volume=80
music_enabled=true

[video]
fullscreen=false
resolution=1920x1080

[controls]
jump_key=space
```

## Settings Include

The `settings.nvgt` include provides a higher-level interface for game settings that wraps INI functionality with type-safe access:

```NVGT
#include "settings.nvgt"

settings game_settings;

void main() {
    // Open or create settings file
    game_settings.set_filename("game_settings.ini");
    
    // Write settings
    game_settings.write_number("audio", "master_volume", 80);
    game_settings.write_number("audio", "sfx_volume", 100);
    game_settings.write_bool("audio", "music_enabled", true);
    game_settings.write_string("player", "name", "Hero");
    
    // Read settings with defaults
    double master_vol = game_settings.read_number("audio", "master_volume", 100);
    bool music_on = game_settings.read_bool("audio", "music_enabled", true);
    string name = game_settings.read_string("player", "name", "Player");
    
    // Check if key exists
    if (game_settings.key_exists("player", "last_save")) {
        // Load last save...
    }
    
    // Delete a key
    game_settings.delete_key("player", "temp_data");
    
    // Delete entire section
    game_settings.delete_section("debug");
}
```

## Encrypted Saves

For protecting save data from tampering, combine serialization with NVGT's encryption:

```NVGT
const string ENCRYPTION_KEY = "your-secret-key-here";

void save_encrypted() {
    dictionary save_data;
    save_data["score"] = 999999;
    save_data["unlocked_all"] = true;
    
    string data = save_data.serialize();
    
    // Encrypt the serialized data
    string encrypted = string_aes_encrypt(data, ENCRYPTION_KEY);
    
    // Save encrypted data
    file f;
    f.open("savegame.enc", "wb");
    f.write(encrypted);
    f.close();
}

void load_encrypted() {
    file f;
    f.open("savegame.enc", "rb");
    string encrypted = f.read();
    f.close();
    
    // Decrypt
    string data = string_aes_decrypt(encrypted, ENCRYPTION_KEY);
    
    if (data.is_empty()) {
        alert("Error", "Save file corrupted or tampered with!");
        return;
    }
    
    dictionary@ save_data = deserialize(data);
    // Use save_data...
}
```

**Security Note**: The encryption key should not be stored in plain text in your script if you want real protection. Consider deriving it from hardware IDs or using other obfuscation techniques. Remember that determined hackers can always find ways to modify local saves.

## Datastreams

For low-level binary data manipulation, NVGT provides datastream classes:

```NVGT
void write_binary_data() {
    datastream ds;
    
    // Write various types
    ds.write_int(42);
    ds.write_float(3.14159);
    ds.write_string("Hello, World!");
    ds.write_bool(true);
    
    // Get the binary data
    string data = ds.str();
    
    // Write to file
    file f;
    f.open("data.bin", "wb");
    f.write(data);
    f.close();
}

void read_binary_data() {
    file f;
    f.open("data.bin", "rb");
    string data = f.read();
    f.close();
    
    datastream ds(data);
    
    // Read in same order as written
    int num = ds.read_int();
    float pi = ds.read_float();
    string text = ds.read_string();
    bool flag = ds.read_bool();
}
```

Datastreams are useful for:
* Network packet construction
* Custom binary file formats
* Memory-efficient data storage
* Interfacing with external systems

## Version Compatibility

When updating your game, save file formats may change. Handle this gracefully:

```NVGT
const int SAVE_VERSION = 3;

void save_game_versioned() {
    dictionary save_data;
    save_data["_version"] = SAVE_VERSION;
    save_data["player_name"] = player_name;
    save_data["health"] = health;
    // New in version 2
    save_data["mana"] = mana;
    // New in version 3
    save_data["achievements"] = achievements;
    
    string data = save_data.serialize();
    // Save...
}

void load_game_versioned() {
    // Load and deserialize...
    dictionary@ save_data = deserialize(file_contents);
    
    int version = 1;
    save_data.get("_version", version);
    
    // Load base data (all versions)
    save_data.get("player_name", player_name);
    save_data.get("health", health);
    
    // Version 2+ features
    if (version >= 2) {
        save_data.get("mana", mana);
    } else {
        mana = 100;  // Default for old saves
    }
    
    // Version 3+ features
    if (version >= 3) {
        save_data.get("achievements", achievements);
    } else {
        achievements.resize(0);  // No achievements in old saves
    }
}
```

## Best Practices

### 1. Use Meaningful Keys

```NVGT
// Good
save_data["player_health"] = health;
save_data["current_level"] = level;

// Bad
save_data["ph"] = health;
save_data["l"] = level;
```

### 2. Always Handle Missing Data

```NVGT
int health = 100;  // Default value
save_data.get("health", health);  // Only overwrites if key exists
```

### 3. Validate Loaded Data

```NVGT
save_data.get("health", health);
if (health < 0 or health > max_health) {
    health = max_health;  // Sanitize invalid data
}
```

### 4. Use Constants for Keys

```NVGT
const string KEY_HEALTH = "health";
const string KEY_SCORE = "score";

save_data[KEY_HEALTH] = health;
save_data.get(KEY_HEALTH, health);
```

### 5. Implement Auto-Save

```NVGT
timer auto_save_timer;
const int AUTO_SAVE_INTERVAL = 60000;  // 1 minute

void main_loop() {
    if (auto_save_timer.elapsed >= AUTO_SAVE_INTERVAL) {
        save_game();
        auto_save_timer.restart();
    }
}
```

### 6. Keep Multiple Save Slots

```NVGT
void save_to_slot(int slot) {
    dictionary save_data;
    // Populate save_data...
    
    string filename = "save_slot_" + slot + ".dat";
    // Save to filename...
}
```

## Complete Example: RPG Save System

Here is a comprehensive example combining multiple techniques:

```NVGT
#include "speech.nvgt"

const string SAVE_FILE = "rpg_save.dat";
const string SETTINGS_FILE = "rpg_settings.ini";
const int SAVE_VERSION = 1;

class GameState {
    // Player data
    string player_name;
    int health;
    int max_health;
    int level;
    int experience;
    vector position;
    
    // Inventory
    string[] inventory;
    
    // Game progress
    bool[] quests_completed;
    int play_time_seconds;
    
    GameState() {
        player_name = "Hero";
        health = 100;
        max_health = 100;
        level = 1;
        experience = 0;
        position = vector(0, 0, 0);
    }
    
    // Deserialization constructor
    GameState(dictionary@ data) {
        // Load with defaults
        player_name = "Hero";
        data.get("player_name", player_name);
        
        health = 100;
        data.get("health", health);
        
        max_health = 100;
        data.get("max_health", max_health);
        
        level = 1;
        data.get("level", level);
        
        experience = 0;
        data.get("experience", experience);
        
        position = vector(0, 0, 0);
        data.get("position", position);
        
        data.get("inventory", inventory);
        data.get("quests_completed", quests_completed);
        
        play_time_seconds = 0;
        data.get("play_time_seconds", play_time_seconds);
    }
    
    // Serialization
    dictionary@ opCast() {
        dictionary d;
        d["player_name"] = player_name;
        d["health"] = health;
        d["max_health"] = max_health;
        d["level"] = level;
        d["experience"] = experience;
        d["position"] = position;
        d["inventory"] = inventory;
        d["quests_completed"] = quests_completed;
        d["play_time_seconds"] = play_time_seconds;
        return d;
    }
}

GameState@ game;

bool save_game() {
    dictionary save_data;
    save_data["_version"] = SAVE_VERSION;
    save_data["_timestamp"] = "" + timestamp_to_datetime(timestamp());
    save_data["game"] = @game;
    
    string data = save_data.serialize();
    
    file f;
    if (!f.open(SAVE_FILE, "wb")) {
        return false;
    }
    
    f.write(data);
    f.close();
    
    speak("Game saved.");
    return true;
}

bool load_game() {
    file f;
    if (!f.open(SAVE_FILE, "rb")) {
        speak("No save file found.");
        return false;
    }
    
    string data = f.read();
    f.close();
    
    dictionary@ save_data = deserialize(data);
    if (save_data is null) {
        speak("Save file corrupted!");
        return false;
    }
    
    int version = 0;
    save_data.get("_version", version);
    
    if (version > SAVE_VERSION) {
        speak("Save file is from a newer version of the game!");
        return false;
    }
    
    @game = cast<GameState@>(save_data["game"]);
    
    if (game is null) {
        speak("Failed to load game state!");
        return false;
    }
    
    speak("Welcome back, " + game.player_name + "!");
    return true;
}

void main() {
    show_window("RPG Save Demo");
    
    @game = GameState();
    
    speak("Press S to save, L to load, N for new game, Escape to quit.");
    
    while (true) {
        wait(5);
        
        if (key_pressed(KEY_ESCAPE)) break;
        
        if (key_pressed(KEY_S)) {
            save_game();
        }
        
        if (key_pressed(KEY_L)) {
            load_game();
        }
        
        if (key_pressed(KEY_N)) {
            @game = GameState();
            speak("New game started.");
        }
    }
}
```

## Summary

NVGT provides flexible serialization options for any game's needs:

* **Dictionary serialization**: Best for game saves with complex nested data
* **JSON**: Best for human-readable configuration and web APIs
* **INI files**: Best for simple settings with sections
* **Settings include**: Best for type-safe game options
* **Encryption**: Essential for protecting save data integrity
* **Datastreams**: Best for custom binary formats

Choose the approach that best fits your game's requirements, and always implement version handling to maintain compatibility as your game evolves.
