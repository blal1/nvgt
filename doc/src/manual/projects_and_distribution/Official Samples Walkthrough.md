# Official Samples Walkthrough

This guide provides a comprehensive architectural walkthrough of all official NVGT sample applications found in the `nvgt_extra/samples/` directory. Each sample demonstrates specific NVGT APIs and patterns that you can adapt for your own games.

## Overview

The official samples cover a range of common game development tasks:

| Sample | Key APIs | Purpose |
|--------|----------|---------|
| NVGTPlayer | sound, input_box, key handling | Audio streaming player |
| cmd audio player | async, thread_event, cin/cout | Threading and console I/O |
| coordinate_map_example | coordinate_map | Low-level spatial queries |
| map_test | map.nvgt include | High-level map scripting |
| sound environment example | sound_environment, mixer | Acoustic simulation |
| sqlite_pack | nvgt_sqlite plugin | Database-backed file packs |
| tabulated_settings | audio_form | Multi-tabbed settings UI |
| dialog_sample | dialog.nvgt include | Dialog boxes in the game window |
| log_kit_sample | log_kit.nvgt include | Logging |
| timed_action sample | timed_action.nvgt include | Repeating or cooldown actions |

---

## NVGTPlayer

**Location:** `nvgt_extra/samples/NVGTPlayer/player.nvgt`

A simple audio streaming player that demonstrates loading and controlling web audio streams.

### APIs Used

- `sound` class: Audio playback
- `sound.load_url()`: Stream audio from HTTP/HTTPS URLs
- `sound.play()`, `sound.pause()`: Playback control
- `sound.volume`: Volume property
- `input_box()`: User text input dialog
- `show_window()`: Create application window
- `key_pressed()`, `key_down()`: Input handling
- `speak()`: Screen reader output

### Key Code Patterns

**Loading a URL stream:**
```nvgt
const string url = input_box("URL", "Enter stream URL", "https://...");
if (!player.load_url(url)) {
    alert("Error", "Failed to load URL");
    exit();
}
player.volume = -40;  // Set initial volume
player.play();
```

**Volume control with key repeats:**
```nvgt
if (key_down(KEY_UP)) player.volume = player.volume + 1;
if (key_down(KEY_DOWN)) player.volume = player.volume - 1;
```

**Mute toggle:**
```nvgt
if (key_pressed(KEY_M)) {
    if (player.volume > -100) player.volume = -100;
    else player.volume = last_volume;
}
```

### How to Adapt

- Replace the input box with a preset list of stations for a radio tuner
- Add seeking for local files (web streams typically don't support seeking)
- Add a visual UI using `audio_form` for accessibility

---

## Command-Line Audio Player

**Location:** `nvgt_extra/samples/cmd audio player (async and console example).nvgt`

Demonstrates threading, synchronization, and console I/O for a command-line audio player.

### APIs Used

- `#pragma console`: Enable console mode
- `async<void>()`: Launch background thread
- `thread_event`: Thread synchronization
- `cin.read_line()`: Console input
- `cout`: Console output
- `sound.load()`, `sound.play()`: File playback

### Key Code Patterns

**Thread synchronization pattern:**
```nvgt
thread_event has_command, read_command(THREAD_EVENT_MANUAL_RESET);

void read_commands() {
    while (!read_command.try_wait(5)) {
        string cmd = cin.read_line();
        if (cmd.empty()) continue;
        command = cmd;
        has_command.set();      // Signal main thread
        read_command.wait();    // Wait for main thread to process
        read_command.reset();
    }
}
```

**Main loop processing:**
```nvgt
void main() {
    async<void>(read_commands);  // Start reader thread
    while (true) {
        if (has_command.try_wait(5)) {
            parse_command(command);
            read_command.set();  // Signal reader to continue
        }
    }
}
```

### How to Adapt

- Extend command parsing for playlists, volume control, seeking
- Add a help command listing available commands
- Use this pattern for any console-based interactive application

---

## Coordinate Map Example

**Location:** `nvgt_extra/samples/coordinate_map_example.nvgt`

Demonstrates NVGT's built-in `coordinate_map` for spatial queries with custom data storage.

### APIs Used

- `coordinate_map`: Spatial data structure
- `coordinate_map.add_area()`: Register areas
- `coordinate_map.get_area()`: Query by position
- `coordinate_map_area`: Query result
- `any` type for storing arbitrary data

### Key Code Patterns

**Custom tile class with coordinate map:**
```nvgt
class tile {
    string type;
    tile(string type) { this.type = type; }
}

coordinate_map m;
int priority_counter = 0;

void add_tile(int minx, int maxx, int miny, int maxy, int minz, int maxz, 
              double rotation, string type) {
    // Store handle in primary_data via any type
    m.add_area(minx, maxx, miny, maxy, minz, maxz, rotation, 
               @tile(type), type, "", "", ++priority_counter, 1 << 3);
}
```

**Retrieving custom objects:**
```nvgt
tile@ get_tile(int x, int y, int z) {
    coordinate_map_area@ t = m.get_area(x, y, z, -1, 0, null, 1 << 3);
    if (@t == null) return null;
    tile@ data;
    t.primary_data.retrieve(@data);  // Extract from any
    return data;
}
```

### How to Adapt

- Use for collision detection, trigger zones, or pathfinding
- Combine with sound_pool for positioned audio
- Store more complex game objects with additional properties

---

## Map Test

**Location:** `nvgt_extra/samples/map_test.nvgt`

Demonstrates the high-level `map.nvgt` include for script-defined maps.

### APIs Used

- `map.nvgt` include
- `load_map()`: Load map from source or bytecode
- `compile_map()`: Compile to bytecode
- Map scripting functions: `tile()`, `seed()`, `choice()`
- Class inheritance for custom map types

### Key Code Patterns

**Custom map class with extended properties:**
```nvgt
class my_map : map {
    string description;
}

namespace map_functions {
    void set_description(string description) {
        cast<my_map@>(map).description = description;
    }
}
```

**Loading with error handling:**
```nvgt
string[] err;
my_map@ m = cast<my_map@>(load_map(map_code, true, my_map(), err));
if (@m == null) {
    alert("fail", join(err, "\r\n"));
    exit();
}
```

**Compile and reload from bytecode:**
```nvgt
string bytecode = compile_map(map_code, false, err);
@m = cast<my_map@>(load_map(bytecode, false, my_map(), err));
```

### How to Adapt

- Distribute maps as bytecode for faster loading
- Add custom map functions for game-specific features
- Use `seed()` and `choice()` for procedural generation

---

## Sound Environment Example

**Location:** `nvgt_extra/samples/sound environment example.nvgt`

Demonstrates acoustic simulation with materials, reverb, and spatial audio.

### APIs Used

- `sound_environment`: Acoustic simulation
- `sound_environment.add_material()`: Define acoustic materials
- `sound_environment.add_box()`: Create environmental geometry
- `sound_environment.set_listener()`: Update listener position
- `sound_environment.new_sound()`: Create positioned sounds
- `mixer`: Audio routing with effects
- `mixer.set_fx()`: Apply reverb/effects

### Key Code Patterns

**Setting up acoustic environment:**
```nvgt
sound_environment env;
mixer m;

// Define custom material with absorption and transmission properties
env.add_material("test", 0.4, 0.6, 0.8, 0.3, 0.9, 0.2, 0.9, false);

// Create sound through environment
@s = env.new_sound();
s.load_url("http://live.powerhitz.com/...");
s.set_mixer(m);

// Apply reverb to mixer
m.set_fx("$my_reverb:freeverb:0.30:0.60:0.4:0.3:1.0");

// Add geometry
env.add_box("concrete", -10, 10, 5, 5, 0, 10);
```

**Movement with environment update:**
```nvgt
if (key_repeating(KEY_UP)) {
    env.set_listener(lx, ly, lz += 0.1, r);
}
env.update();  // Process acoustic changes
```

### Available Materials

Built-in materials: air, generic, brick, concrete, ceramic, gravel, glass, carpet, plaster, wood, metal, rock

### How to Adapt

- Create indoor/outdoor transitions with different materials
- Add dynamic obstacles that affect sound propagation
- Combine with coordinate_map for automatic material assignment

---

## SQLite Pack

**Location:** `nvgt_extra/samples/sqlite_pack.nvgt`

Demonstrates using SQLite as an encrypted file pack for game assets.

### APIs Used

- `#pragma plugin nvgt_sqlite`: Load SQLite plugin
- `sqlite_pack`: SQLite-backed file storage
- `SQLITE_PACK_OPEN_MODE_*`: Open mode flags
- Stream-based file reading

### Key Code Patterns

**Creating an encrypted pack:**
```nvgt
sqlite_pack p;
p.open("data.pack", SQLITE_PACK_OPEN_MODE_READ_WRITE | SQLITE_PACK_OPEN_MODE_CREATE, "your_key_here");
p.add_file("readme.md", "readme.md");  // Add file from disk
p.close();
```

**Reading from pack:**
```nvgt
p.open("data.pack", SQLITE_PACK_OPEN_MODE_READ_ONLY, "your_key_here");
auto@ stream = p.get_file("readme.md");
string text = stream.read();
stream.close();
p.close();
```

### How to Adapt

- Use for all game assets (sounds, maps, scripts)
- Implement asset versioning with SQLite queries
- Create mod support by layering multiple packs

---

## Tabulated Settings Panel

**Location:** `nvgt_extra/samples/tabulated_settings.nvgt`

Demonstrates a multi-tabbed settings dialog using `audio_form` subforms.

### APIs Used

- `audio_form`: Accessible UI forms
- `create_tab_panel()`: Tab selection control
- `create_subform()`: Embed forms within forms
- `set_subform()`: Dynamic form switching
- `create_checkbox()`: Boolean settings
- Keyboard shortcut handling across tabs

### Key Code Patterns

**Tab panel with subforms:**
```nvgt
// Create separate forms for each category
audio_form fc_general, fc_gameplay;
fc_general.create_window();
int f_logostart = fc_general.create_checkbox("Play &logo on startup", logostart);

// Main form with tab panel
audio_form f;
f.create_window("Settings", false, true);
int f_category_list = f.create_tab_panel("&Category");
int f_category_display = f.create_subform("General settings", @fc_general);
```

**Category switching:**
```nvgt
settings_category@[] categories = {
    settings_category("General", @fc_general),
    settings_category("Gameplay", @fc_gameplay)
};

// When selection changes:
if (@last_category != @selected_category) {
    @last_category = @selected_category;
    f.set_subform(f_category_display, @selected_category.f);
    f.set_caption(f_category_display, selected_category.name + " settings");
}
```

**Global shortcuts from category list:**
```nvgt
if (f.get_current_focus() == f_category_list && (key_down(KEY_LALT) || key_down(KEY_RALT))) {
    for (uint i = 0; i < categories.length(); i++) {
        if (categories[i].f.check_shortcuts(true)) {
            // Switch to that category and focus the control
            f.set_list_position(f_category_list, i);
            f.focus(f_category_display);
            break;
        }
    }
}
```

### How to Adapt

- Add more categories (Audio, Controls, Accessibility)
- Save/load settings to file using JSON or INI format
- Add slider controls for volume and sensitivity
- Implement per-game presets

---

## Common Patterns Across Samples

### Error Handling

All samples demonstrate proper error checking:
```nvgt
if (!player.load(cmd)) {
    cout << "not a valid audio file\n";
    return;
}
```

### Main Loop Structure

```nvgt
void main() {
    // Setup
    show_window("Title");
    
    // Main loop
    while (!key_pressed(KEY_ESCAPE)) {
        wait(5);  // Don't hog CPU
        // Process input and update state
    }
    
    // Cleanup
    pool.destroy_all();
}
```

### Resource Management

```nvgt
// Open resources
p.open("data.pack", ...);

// Use them
// ...

// Always close
p.close();
```

## Next Steps

After studying these samples, consider:

1. Combining patterns (e.g., tabulated settings with SQLite storage)
2. Adding accessibility features from `audio_form` to any UI
3. Using the threading pattern for network operations
4. Building a complete game using `coordinate_map` or `map.nvgt`

Each sample is designed to be a starting point. Feel free to modify, extend, and combine them for your own projects!
