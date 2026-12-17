# Game Programming in Practice

This multi-part tutorial guides you through creating a complete, polished audio game from scratch. By the end, you will have built a playable game with 3D audio, enemies, combat, menus, scoring, and save/load functionality—while learning essential game development concepts along the way.

## Introduction

The best way to learn game development is by building actual games. This tutorial takes a hands-on approach, introducing programming concepts as we need them to solve real game development challenges.

We will build a game called **Sound Survivor**: a 3D audio survival game where you navigate a hostile environment, avoid or defeat enemies, collect items, and try to achieve the highest score possible.

### What You Will Learn

* Structuring a game project
* Implementing a game loop with proper timing
* 3D audio positioning and spatial sound
* Player movement and input handling
* Entity management (enemies, items)
* Combat systems and health
* Menu systems and UI
* Score tracking and high scores
* Saving and loading game state
* Polishing and packaging for distribution

### Prerequisites

* Basic understanding of NVGT syntax (variables, functions, loops)
* NVGT installed on your system
* A text editor
* Some sound files (we will use simple placeholder sounds)

## Part I: Core Loop, Player Movement, and 3D Audio

Let us begin by creating the foundation of our game: a window, a game loop, and a player that can move through a 3D audio environment.

### Project Setup

Create a new folder called `sound_survivor` and create these files:

* `main.nvgt` - Entry point
* `game.nvgt` - Game logic
* `player.nvgt` - Player class
* `audio.nvgt` - Audio management

### The Main Entry Point

**main.nvgt:**

```NVGT
#include "speech.nvgt"
#include "game.nvgt"

void main() {
    show_window("Sound Survivor");
    speak("Sound Survivor. Press enter to start, or escape to quit.");
    
    while (true) {
        wait(5);
        
        if (key_pressed(KEY_ESCAPE)) {
            break;
        }
        
        if (key_pressed(KEY_RETURN)) {
            run_game();
            speak("Game over. Press enter to play again, or escape to quit.");
        }
    }
    
    speak("Thanks for playing!");
}
```

### The Game State

**game.nvgt:**

```NVGT
#include "player.nvgt"
#include "audio.nvgt"

// Game constants
const int WORLD_SIZE = 100;
const int GAME_TIME_LIMIT = 120000;  // 2 minutes in milliseconds

// Game state
bool game_running = false;
int score = 0;
timer game_timer;

void run_game() {
    initialize_game();
    game_loop();
    cleanup_game();
}

void initialize_game() {
    game_running = true;
    score = 0;
    game_timer.restart();
    
    initialize_audio();
    initialize_player();
    
    speak("Game started! Use arrow keys to move. Find items and avoid enemies!");
}

void game_loop() {
    timer frame_timer;
    
    while (game_running) {
        float delta = frame_timer.elapsed / 1000.0;
        frame_timer.restart();
        
        wait(5);
        
        // Check for quit
        if (key_pressed(KEY_ESCAPE)) {
            game_running = false;
            break;
        }
        
        // Check time limit
        if (game_timer.elapsed >= GAME_TIME_LIMIT) {
            speak("Time's up!");
            game_running = false;
            break;
        }
        
        // Update game systems
        update_player(delta);
        update_audio();
        
        // Report time remaining every 30 seconds
        int remaining = (GAME_TIME_LIMIT - game_timer.elapsed) / 1000;
        if (key_pressed(KEY_T)) {
            speak(remaining + " seconds remaining.");
        }
    }
}

void cleanup_game() {
    cleanup_audio();
    speak("Final score: " + score + " points.");
}
```

### The Player

**player.nvgt:**

```NVGT
// Player state
float player_x = 50.0;
float player_y = 50.0;
float player_z = 0.0;
float player_facing = 0.0;  // Angle in degrees (0 = north)
int player_health = 100;
int player_max_health = 100;

// Movement settings
const float MOVE_SPEED = 10.0;    // Units per second
const float TURN_SPEED = 180.0;   // Degrees per second

// Footstep timing
timer footstep_timer;
const int FOOTSTEP_INTERVAL = 400;  // Milliseconds between footsteps

// Sounds
sound footstep_sound;

void initialize_player() {
    player_x = 50.0;
    player_y = 50.0;
    player_z = 0.0;
    player_facing = 0.0;
    player_health = player_max_health;
    
    footstep_sound.load("footstep.ogg");
    footstep_timer.restart();
}

void update_player(float delta) {
    bool moved = false;
    
    // Turning
    if (key_down(KEY_LEFT)) {
        player_facing -= TURN_SPEED * delta;
        if (player_facing < 0) player_facing += 360;
    }
    if (key_down(KEY_RIGHT)) {
        player_facing += TURN_SPEED * delta;
        if (player_facing >= 360) player_facing -= 360;
    }
    
    // Movement
    float move_x = 0, move_y = 0;
    
    if (key_down(KEY_UP)) {
        // Move forward in facing direction
        float rad = player_facing * 3.14159 / 180.0;
        move_x = sin(rad) * MOVE_SPEED * delta;
        move_y = cos(rad) * MOVE_SPEED * delta;
        moved = true;
    }
    if (key_down(KEY_DOWN)) {
        // Move backward
        float rad = player_facing * 3.14159 / 180.0;
        move_x = -sin(rad) * MOVE_SPEED * delta;
        move_y = -cos(rad) * MOVE_SPEED * delta;
        moved = true;
    }
    
    // Apply movement with boundary checking
    float new_x = player_x + move_x;
    float new_y = player_y + move_y;
    
    if (new_x >= 0 and new_x < WORLD_SIZE) {
        player_x = new_x;
    }
    if (new_y >= 0 and new_y < WORLD_SIZE) {
        player_y = new_y;
    }
    
    // Footstep sounds
    if (moved and footstep_timer.elapsed >= FOOTSTEP_INTERVAL) {
        footstep_sound.stop();
        footstep_sound.play();
        footstep_timer.restart();
    }
    
    // Report position on request
    if (key_pressed(KEY_C)) {
        speak("Position: " + int(player_x) + ", " + int(player_y) + ". Facing: " + get_facing_name());
    }
    
    // Report health on request
    if (key_pressed(KEY_H)) {
        speak("Health: " + player_health + " of " + player_max_health);
    }
}

string get_facing_name() {
    // Convert angle to cardinal direction
    if (player_facing >= 337.5 or player_facing < 22.5) return "north";
    if (player_facing >= 22.5 and player_facing < 67.5) return "northeast";
    if (player_facing >= 67.5 and player_facing < 112.5) return "east";
    if (player_facing >= 112.5 and player_facing < 157.5) return "southeast";
    if (player_facing >= 157.5 and player_facing < 202.5) return "south";
    if (player_facing >= 202.5 and player_facing < 247.5) return "southwest";
    if (player_facing >= 247.5 and player_facing < 292.5) return "west";
    return "northwest";
}

void damage_player(int amount) {
    player_health -= amount;
    if (player_health <= 0) {
        player_health = 0;
        game_running = false;
        speak("You died!");
    }
}
```

### Audio Management

**audio.nvgt:**

```NVGT
#include "sound_pool.nvgt"

sound_pool@ pool;
sound ambience;

void initialize_audio() {
    @pool = sound_pool();
    
    // Set up listener at player position
    pool.update_listener_3d(player_x, player_y, player_z);
    
    // Start ambient sound
    ambience.load("ambient.ogg");
    ambience.volume = -15;
    ambience.play_looped();
}

void update_audio() {
    // Update listener position to match player
    pool.update_listener_3d(player_x, player_y, player_z);
}

void cleanup_audio() {
    ambience.stop();
    pool.destroy_all();
}

// Helper to play positioned sounds
int play_sound_3d(string filename, float x, float y, float z, bool looping = false) {
    return pool.play_3d(filename, player_x, player_y, player_z, x, y, z, looping);
}
```

### Testing Part I

At this point, you can test the basic framework:

1. Create placeholder sound files (`footstep.ogg`, `ambient.ogg`) in your project folder
2. Run `main.nvgt`
3. Press Enter to start
4. Use arrow keys to move and turn
5. Press C for coordinates, H for health, T for time
6. Press Escape to quit

You now have a functional game loop with player movement and basic audio!

## Part II: Entities, Enemies, and Combat

Now let us add things to interact with: collectible items and dangerous enemies.

### Entity Base Class

Create **entity.nvgt:**

```NVGT
class entity {
    float x, y, z;
    bool active;
    string name;
    int sound_slot;
    
    entity() {
        x = 0;
        y = 0;
        z = 0;
        active = true;
        name = "entity";
        sound_slot = -1;
    }
    
    void update(float delta) {
        // Override in subclasses
    }
    
    float distance_to_player() {
        float dx = x - player_x;
        float dy = y - player_y;
        float dz = z - player_z;
        return sqrt(dx*dx + dy*dy + dz*dz);
    }
    
    void destroy() {
        active = false;
        if (sound_slot >= 0) {
            pool.destroy_sound(sound_slot);
            sound_slot = -1;
        }
    }
}
```

### Collectible Items

Create **item.nvgt:**

```NVGT
#include "entity.nvgt"

class item : entity {
    int point_value;
    string pickup_message;
    
    item(float px, float py, int points, string msg) {
        x = px;
        y = py;
        z = 0;
        point_value = points;
        pickup_message = msg;
        name = "item";
        
        // Items emit a subtle sound
        sound_slot = play_sound_3d("item_hum.ogg", x, y, z, true);
    }
    
    void update(float delta) override {
        if (!active) return;
        
        // Check if player is close enough to collect
        if (distance_to_player() < 2.0) {
            collect();
        }
    }
    
    void collect() {
        score += point_value;
        speak(pickup_message + " Plus " + point_value + " points!");
        
        // Play pickup sound at item location
        play_sound_3d("pickup.ogg", x, y, z, false);
        
        destroy();
    }
}

// Item manager
item@[] items;

void spawn_item() {
    float ix = random(5, WORLD_SIZE - 5);
    float iy = random(5, WORLD_SIZE - 5);
    int points = random(10, 50);
    
    item@ new_item = item(ix, iy, points, "Got an item!");
    items.insert_last(new_item);
}

void update_items(float delta) {
    // Update all items
    for (uint i = 0; i < items.length(); i++) {
        if (items[i].active) {
            items[i].update(delta);
        }
    }
    
    // Remove inactive items
    for (int i = items.length() - 1; i >= 0; i--) {
        if (!items[i].active) {
            items.remove_at(i);
        }
    }
}

void cleanup_items() {
    for (uint i = 0; i < items.length(); i++) {
        items[i].destroy();
    }
    items.resize(0);
}
```

### Enemies

Create **enemy.nvgt:**

```NVGT
#include "entity.nvgt"

class enemy : entity {
    float speed;
    int damage;
    timer attack_timer;
    int attack_cooldown;
    
    enemy(float px, float py, float spd, int dmg) {
        x = px;
        y = py;
        z = 0;
        speed = spd;
        damage = dmg;
        attack_cooldown = 1500;  // 1.5 seconds between attacks
        name = "enemy";
        
        // Enemies make noise
        sound_slot = play_sound_3d("enemy_growl.ogg", x, y, z, true);
    }
    
    void update(float delta) override {
        if (!active) return;
        
        // Move toward player
        float dx = player_x - x;
        float dy = player_y - y;
        float dist = sqrt(dx*dx + dy*dy);
        
        if (dist > 0.1) {
            // Normalize and apply speed
            x += (dx / dist) * speed * delta;
            y += (dy / dist) * speed * delta;
            
            // Update sound position
            if (sound_slot >= 0) {
                pool.update_sound_3d(sound_slot, x, y, z);
            }
        }
        
        // Attack if close to player
        if (dist < 3.0 and attack_timer.elapsed >= attack_cooldown) {
            attack();
            attack_timer.restart();
        }
    }
    
    void attack() {
        damage_player(damage);
        play_sound_3d("enemy_attack.ogg", x, y, z, false);
        speak("Hit! " + player_health + " health remaining.");
    }
    
    void take_damage(int amount) {
        // For now, enemies die in one hit
        play_sound_3d("enemy_death.ogg", x, y, z, false);
        speak("Enemy defeated! Plus 100 points!");
        score += 100;
        destroy();
    }
}

// Enemy manager
enemy@[] enemies;

void spawn_enemy() {
    // Spawn at edge of world, away from player
    float ex, ey;
    
    int edge = random(0, 3);
    switch (edge) {
        case 0: ex = 0; ey = random(0, WORLD_SIZE); break;
        case 1: ex = WORLD_SIZE; ey = random(0, WORLD_SIZE); break;
        case 2: ex = random(0, WORLD_SIZE); ey = 0; break;
        case 3: ex = random(0, WORLD_SIZE); ey = WORLD_SIZE; break;
    }
    
    float spd = random(3, 6);
    int dmg = random(5, 15);
    
    enemy@ new_enemy = enemy(ex, ey, spd, dmg);
    enemies.insert_last(new_enemy);
}

void update_enemies(float delta) {
    for (uint i = 0; i < enemies.length(); i++) {
        if (enemies[i].active) {
            enemies[i].update(delta);
        }
    }
    
    for (int i = enemies.length() - 1; i >= 0; i--) {
        if (!enemies[i].active) {
            enemies.remove_at(i);
        }
    }
}

void cleanup_enemies() {
    for (uint i = 0; i < enemies.length(); i++) {
        enemies[i].destroy();
    }
    enemies.resize(0);
}
```

### Player Combat

Add to **player.nvgt:**

```NVGT
// Add combat capability
timer attack_timer;
const int PLAYER_ATTACK_COOLDOWN = 500;
const float PLAYER_ATTACK_RANGE = 5.0;
const int PLAYER_DAMAGE = 25;

void player_attack() {
    if (attack_timer.elapsed < PLAYER_ATTACK_COOLDOWN) {
        return;
    }
    attack_timer.restart();
    
    // Play attack sound
    sound attack_sound;
    attack_sound.load("player_attack.ogg");
    attack_sound.play();
    
    // Check for enemies in range and in front of player
    bool hit_something = false;
    
    for (uint i = 0; i < enemies.length(); i++) {
        if (!enemies[i].active) continue;
        
        float dist = enemies[i].distance_to_player();
        if (dist > PLAYER_ATTACK_RANGE) continue;
        
        // Check if enemy is in front of player (within 45 degrees)
        float dx = enemies[i].x - player_x;
        float dy = enemies[i].y - player_y;
        float angle_to_enemy = atan2(dx, dy) * 180.0 / 3.14159;
        if (angle_to_enemy < 0) angle_to_enemy += 360;
        
        float angle_diff = abs(angle_to_enemy - player_facing);
        if (angle_diff > 180) angle_diff = 360 - angle_diff;
        
        if (angle_diff < 45) {
            enemies[i].take_damage(PLAYER_DAMAGE);
            hit_something = true;
            break;  // Only hit one enemy per attack
        }
    }
    
    if (!hit_something) {
        speak("Miss!");
    }
}
```

### Updating the Game Loop

Modify **game.nvgt** to include entities:

```NVGT
#include "item.nvgt"
#include "enemy.nvgt"

// Spawn timers
timer item_spawn_timer;
timer enemy_spawn_timer;
const int ITEM_SPAWN_INTERVAL = 5000;
const int ENEMY_SPAWN_INTERVAL = 8000;

void initialize_game() {
    // ... existing code ...
    
    item_spawn_timer.restart();
    enemy_spawn_timer.restart();
    
    // Spawn initial items
    for (int i = 0; i < 5; i++) {
        spawn_item();
    }
}

void game_loop() {
    // ... existing loop code, add:
    
    update_items(delta);
    update_enemies(delta);
    
    // Spawn new entities
    if (item_spawn_timer.elapsed >= ITEM_SPAWN_INTERVAL) {
        spawn_item();
        item_spawn_timer.restart();
    }
    
    if (enemy_spawn_timer.elapsed >= ENEMY_SPAWN_INTERVAL) {
        spawn_enemy();
        enemy_spawn_timer.restart();
    }
    
    // Player attack
    if (key_pressed(KEY_SPACE)) {
        player_attack();
    }
}

void cleanup_game() {
    cleanup_items();
    cleanup_enemies();
    // ... existing cleanup ...
}
```

## Part III: Menus, Scoring, Save/Load, and Polish

Now let us add the finishing touches that make a game feel complete.

### Menu System

Create **menu.nvgt:**

```NVGT
#include "form.nvgt"

int show_main_menu() {
    audio_form menu;
    
    menu.create_window("Sound Survivor - Main Menu");
    int btn_new = menu.create_button("new_game", "New Game");
    int btn_continue = menu.create_button("continue", "Continue");
    int btn_high = menu.create_button("high_scores", "High Scores");
    int btn_help = menu.create_button("help", "How to Play");
    int btn_quit = menu.create_button("quit", "Quit");
    
    menu.focus(btn_new);
    
    while (true) {
        wait(5);
        menu.monitor();
        
        if (menu.is_pressed(btn_new)) return 1;
        if (menu.is_pressed(btn_continue)) return 2;
        if (menu.is_pressed(btn_high)) return 3;
        if (menu.is_pressed(btn_help)) return 4;
        if (menu.is_pressed(btn_quit)) return 0;
        
        if (key_pressed(KEY_ESCAPE)) return 0;
    }
    
    return 0;
}

void show_help() {
    string help_text = "Sound Survivor - How to Play\n\n";
    help_text += "Arrow keys: Move and turn\n";
    help_text += "Space: Attack\n";
    help_text += "C: Check coordinates\n";
    help_text += "H: Check health\n";
    help_text += "T: Check time remaining\n";
    help_text += "Escape: Pause or quit\n\n";
    help_text += "Collect items for points and avoid or defeat enemies!\n";
    help_text += "Survive as long as possible to get the highest score.";
    
    alert("How to Play", help_text);
}
```

### High Scores

Create **scores.nvgt:**

```NVGT
class high_score {
    string name;
    int score;
    string date;
    
    high_score() {
        name = "";
        score = 0;
        date = "";
    }
    
    high_score(dictionary@ data) {
        data.get("name", name);
        data.get("score", score);
        data.get("date", date);
    }
    
    dictionary@ opCast() {
        dictionary d;
        d["name"] = name;
        d["score"] = score;
        d["date"] = date;
        return d;
    }
}

high_score@[] high_scores;
const int MAX_HIGH_SCORES = 10;
const string SCORES_FILE = "high_scores.dat";

void load_high_scores() {
    high_scores.resize(0);
    
    file f;
    if (!f.open(SCORES_FILE, "rb")) return;
    
    string data = f.read();
    f.close();
    
    dictionary@ scores_data = deserialize(data);
    if (scores_data is null) return;
    
    high_score@[]@ loaded;
    scores_data.get("scores", @loaded);
    
    if (loaded !is null) {
        for (uint i = 0; i < loaded.length(); i++) {
            high_scores.insert_last(loaded[i]);
        }
    }
}

void save_high_scores() {
    dictionary scores_data;
    scores_data["scores"] = high_scores;
    
    string data = scores_data.serialize();
    
    file f;
    f.open(SCORES_FILE, "wb");
    f.write(data);
    f.close();
}

bool is_high_score(int new_score) {
    if (high_scores.length() < MAX_HIGH_SCORES) return true;
    return new_score > high_scores[high_scores.length() - 1].score;
}

void add_high_score(string name, int new_score) {
    high_score@ hs = high_score();
    hs.name = name;
    hs.score = new_score;
    hs.date = timestamp_to_datetime(timestamp());
    
    // Insert in sorted position
    bool inserted = false;
    for (uint i = 0; i < high_scores.length(); i++) {
        if (new_score > high_scores[i].score) {
            high_scores.insert_at(i, hs);
            inserted = true;
            break;
        }
    }
    
    if (!inserted) {
        high_scores.insert_last(hs);
    }
    
    // Trim to max size
    while (high_scores.length() > MAX_HIGH_SCORES) {
        high_scores.remove_last();
    }
    
    save_high_scores();
}

void show_high_scores() {
    if (high_scores.length() == 0) {
        alert("High Scores", "No high scores yet!");
        return;
    }
    
    string text = "High Scores\n\n";
    for (uint i = 0; i < high_scores.length(); i++) {
        text += (i + 1) + ". " + high_scores[i].name + " - " + high_scores[i].score + "\n";
    }
    
    alert("High Scores", text);
}
```

### Save/Load Game State

Create **savegame.nvgt:**

```NVGT
const string SAVE_FILE = "savegame.dat";

bool save_exists() {
    file f;
    return f.open(SAVE_FILE, "rb");
}

void save_game_state() {
    dictionary save_data;
    
    // Player data
    save_data["player_x"] = player_x;
    save_data["player_y"] = player_y;
    save_data["player_z"] = player_z;
    save_data["player_facing"] = player_facing;
    save_data["player_health"] = player_health;
    
    // Game state
    save_data["score"] = score;
    save_data["time_remaining"] = GAME_TIME_LIMIT - game_timer.elapsed;
    
    // Serialize and save
    string data = save_data.serialize();
    
    file f;
    f.open(SAVE_FILE, "wb");
    f.write(data);
    f.close();
    
    speak("Game saved.");
}

bool load_game_state() {
    file f;
    if (!f.open(SAVE_FILE, "rb")) {
        speak("No saved game found.");
        return false;
    }
    
    string data = f.read();
    f.close();
    
    dictionary@ save_data = deserialize(data);
    if (save_data is null) {
        speak("Save file corrupted.");
        return false;
    }
    
    // Restore player data
    save_data.get("player_x", player_x);
    save_data.get("player_y", player_y);
    save_data.get("player_z", player_z);
    save_data.get("player_facing", player_facing);
    save_data.get("player_health", player_health);
    
    // Restore game state
    save_data.get("score", score);
    
    int time_remaining = GAME_TIME_LIMIT;
    save_data.get("time_remaining", time_remaining);
    // Note: You would need to adjust the timer accordingly
    
    speak("Game loaded.");
    return true;
}

void delete_save() {
    file_delete(SAVE_FILE);
}
```

### Updated Main

**main.nvgt** (final version):

```NVGT
#include "speech.nvgt"
#include "game.nvgt"
#include "menu.nvgt"
#include "scores.nvgt"
#include "savegame.nvgt"

void main() {
    show_window("Sound Survivor");
    load_high_scores();
    
    speak("Sound Survivor");
    
    while (true) {
        int choice = show_main_menu();
        
        switch (choice) {
            case 0:  // Quit
                speak("Thanks for playing!");
                return;
                
            case 1:  // New Game
                delete_save();
                run_game();
                handle_game_over();
                break;
                
            case 2:  // Continue
                if (save_exists()) {
                    if (load_game_state()) {
                        run_game();
                        handle_game_over();
                    }
                } else {
                    speak("No saved game found.");
                }
                break;
                
            case 3:  // High Scores
                show_high_scores();
                break;
                
            case 4:  // Help
                show_help();
                break;
        }
    }
}

void handle_game_over() {
    if (is_high_score(score)) {
        speak("New high score! Enter your name.");
        string name = input_box("High Score!", "Enter your name:", "Player");
        if (!name.is_empty()) {
            add_high_score(name, score);
            speak("High score saved!");
        }
    }
    
    speak("Final score: " + score + " points.");
}
```

### Polish and Finishing Touches

Add these improvements for a polished experience:

**Volume Control:**

```NVGT
float master_volume = 0;

void adjust_volume(float change) {
    master_volume += change;
    if (master_volume > 0) master_volume = 0;
    if (master_volume < -40) master_volume = -40;
    
    // Apply to all sounds...
    speak("Volume: " + int(master_volume + 40) + " percent");
}

// In game loop:
if (key_pressed(KEY_PAGEUP)) adjust_volume(5);
if (key_pressed(KEY_PAGEDOWN)) adjust_volume(-5);
```

**Pause Menu:**

```NVGT
void show_pause_menu() {
    speak("Paused. Press escape to resume, S to save, Q to quit.");
    
    while (true) {
        wait(5);
        
        if (key_pressed(KEY_ESCAPE)) {
            speak("Resuming.");
            return;
        }
        
        if (key_pressed(KEY_S)) {
            save_game_state();
        }
        
        if (key_pressed(KEY_Q)) {
            game_running = false;
            return;
        }
    }
}
```

## Packaging for Distribution

When your game is complete:

1. **Compile**: Right-click your main script and select "Compile script (release)"
2. **Test the compiled version**: Make sure everything works
3. **Gather assets**: Ensure all sound files are in the same folder
4. **Create a readme**: Document controls and system requirements
5. **Distribute**: Share the executable and assets folder

For encryption and protection of your sounds, see the Pack Files and Security Tutorial.

## Summary

Congratulations! You have built a complete audio game with:

* A proper game loop with timing
* 3D audio positioning
* Player movement and combat
* Enemies with AI
* Collectible items
* Menu system
* High score tracking
* Save/load functionality

This foundation can be extended in countless ways:

* Add more enemy types with different behaviors
* Create power-ups and special abilities
* Implement levels with increasing difficulty
* Add multiplayer support
* Create a story mode

The techniques you have learned here apply to virtually any game you want to create. Keep experimenting, keep building, and most importantly, keep having fun!
