# Upgrading From BGT

Since for a while this is where most people who have heard of NVGT will likely start, we will begin by describing the relationship between NVGT and BGT, and more importantly the steps required to upgrade a BGT project to an NVGT one. If you have not heard of BGT or are completely new to game development and are wondering how NVGT can help you, you can probably skip this and move to the fresh start topic.

BGT stands for the Blastbay Gaming Toolkit, and is what initially inspired NVGT to be created after BGT was made into abandonware.

It is important to note that NVGT is not officially endorsed by BGT's developers and contributors, and NVGT is not in any way derived from BGT's source code. The only shared assets between NVGT and BGT are some of BGT's include files such as the audio_form and sound_pool used by many bgt games, which are released under a zlib license.

Our goal is to make the transition as seamless as possible from BGT to NVGT, but here are some things you should know when porting an existing BGT game.

## Quick Start Migration Checklist

If you are porting a BGT game, here is a quick checklist of the most common changes:

1. Change file extension from `.bgt` to `.nvgt`
2. Add `#include "bgt_compat.nvgt"` at the top for maximum compatibility, or manually update function names
3. Update key constants (KEY_PRIOR to KEY_PAGEUP, KEY_LCONTROL to KEY_LCTRL, etc.)
4. Change `array.length` to `array.length()`
5. Update any `tts_voice` method calls to match NVGT's API
6. Replace `set_sound_storage()` with `sound_default_pack` or `sound_pool.pack_file`
7. Replace registry-based `settings` with the new file-based settings.nvgt include
8. Update `#include "pack.dat"` to `#pragma embed pack.dat`
9. Test thoroughly, especially timing-sensitive code

## Missing features
NVGT currently has some missing features compared with BGT. These may be added in the future, or have already been replaced with more flexible options.
* Security functions such as `file_encrypt`, `file_decrypt`, `file_hash` do not exist in NVGT. These may or may not be added, but in the meantime you can encrypt/decrypt/hash files manually by using string_aes_encrypt/decrypt/hash_sha256/sha512.

## Differences
### Functional
Some functions which have the same name as those in BGT work slightly differently.
* `get_last_error`: Currently doesn't trigger in all the situations that BGT does.
* When refering to an array's length, use length as a method call and not as a property. For example, you would use `array.length();` rather than `array.length;`.
* Screen reader functions no longer need to specify the screen reader. If an active screen reader is detected it will automatically speak through there.
* Data encrypted with BGT cannot be decrypted with NVGT, and vice versa.
* The `sound::stream()` method does exist in NVGT, but it's simply an alias to `sound::load()`. For this reason it is recommended that you change all your `stream()` calls to `load()` instead. The `load` function performs an  efficient combination of streaming and preloading by default.
* `load()` contains a second optional argument to pass a pack file. `set_sound_storage()` is no longer used for the moment. However, you can set `sound_pool.pack_file` or even the global `sound_default_pack` property to a pack handle to get a similar effect.
* Take care to check any method calls using the `tts_voice` object as a few methods such as `set_voice` have changed from their BGT counterparts.
* When splitting a string, matching against \r\n is advised as BGT handles this differently. This will result in not having spurious line breaks at the ends of split text.
* The `settings` object no longer writes to the registry, but instead has been replaced by the settings.nvgt include which wraps the previous settings object API, but instead writes to configuration files in various formats.
* The dynamic_menu.bgt include is now called bgt_dynamic_menu.nvgt. This is because NVGT now includes it's own menu class called menu.nvgt.
* There is a type called `var` in the engine now, so you may need to be careful if your project contains any variables named var.
* It's worth noting that unlike BGT, NVGT by default attempts to fully package your game for you including sounds, libraries, documents and any other assets into a .zip file or similar on other platforms intended for distrobution. If you don't like this behavior, you can create a file next to nvgt.exe called config.properties and add the line build.windows_bundle = 0 which will cause NVGT to just produce a standalone executable like BGT did, though you now may need to copy some libraries from the lib folder for the compiled product to run. For more information, see the Compiling your Project for Distribution topic.
* In bgt, you could include pack files with the `#include` directive. In nvgt, we've decided that this should only include code. To embed packs, you can instead add the line `#pragma embed packname.dat` to your project, the extension can be any of your choosing for both code and packs this way.
* Unlike BGT, you can embed multiple packs into an exe. For BGT compatibility, therefore, opening a pack file called `*` will open the first available pack, but it is recommended that you specify a filename such as `*mypack.dat`.
* The `generate_profile` function returns a string which you can write into a file if desired.
* Encrypting/decrypting sounds is done with the `asset_encryptor`/`asset_decryptor` datastreams, rather than with `file_encrypt`/`file_decrypt` functions. You can play encrypted sounds by setting the `sound_default_decryption_key` property.

### Nominal

The names of many functions have changed in NVGT. Some have been renamed for clarity, some have been moved into the objects they are linked to, and some have been replaced with more modern alternatives.

#### Global Functions

Below is a comprehensive list of BGT functions and their NVGT equivalents:
* clipboard_copy_text: clipboard_set_text
* clipboard_read_text: clipboard_get_text
* generate_computer_id: generate_system_fingerprint
* is_game_window_active: is_window_active
* show_game_window: show_window
* screen_reader_is_running: screen_reader_detect (see function in API reference for differing usage)
* screen_reader_speak_interrupt: screen_reader_speak
* screen_reader_stop_speech: screen_reader_silence
* absolute: abs
* arc_cosine: acos
* arc_sine: asin
* arc_tangent: atan
* ceiling: ceil
* cosine: cos
* power: pow
* sine: sin
* square_root: sqrt
* tangent: tan
* serialize: dictionary.serialize
* string_compress: string_deflate
* string_contains: string.find
* string_decompress: string_inflate
* string_decrypt: string_aes_decrypt
* string_encrypt: string_aes_encrypt
* string_hash: separated into two functions (string_hash_sha256, string_hash_sha512)
* string_is_alphanumeric: string.is_alphanumeric
* string_is_digits: string.is_digits
* string_is_lower_case: string.is_lower
* string_is_upper_case: string.is_upper
* string_len: string.length
* string_replace: string.replace
* string_reverse: string.reverse_bytes
* string_split: string.split
* string_to_lower_case: string.lower
* string_to_number: parse_float/parse_double
* string_to_upper_case: string.upper
* The five substring functions string_left, string_mid, string_right, string_trim_left, string_trim_right, have been replaced with just two methods: string.substr and string.slice.

#### Additional Function Changes

**File Operations:**
* file_copy: Use `file_copy()` (unchanged, but verify parameters)
* file_delete: Use `file_delete()` (unchanged)
* file_exists: Use `file_exists()` (unchanged)
* file_get_contents: Use `file` class with `open()` and `read()` methods
* file_put_contents: Use `file` class with `open()` and `write()` methods

**Audio:**
* sound::stream: Use `sound::load()` (stream is now an alias)
* set_sound_storage: Use `sound_default_pack` global property or `sound_pool.pack_file`
* The `sound` class interface is largely the same, but some internal behaviors differ

**Window/Display:**
* show_game_window: Use `show_window()`
* hide_game_window: Use `hide_window()`
* is_game_window_active: Use `is_window_active()`
* set_game_window_title: Use the `window` class methods

**Serialization:**
* serialize: Use `dictionary.serialize()` method
* deserialize: Use `deserialize()` global function (returns dictionary handle)

**Date/Time:**
* DATE_DAY, DATE_MONTH, DATE_YEAR, etc.: Use the `datetime` class
* get_date: Use `datetime` class methods

#### Key Constants

The following key constants are also different:
* KEY_PRIOR: KEY_PAGEUP
* KEY_NEXT: KEY_PAGEDOWN
* KEY_LCONTROL: KEY_LCTRL
* KEY_RCONTROL: KEY_RCTRL
* KEY_LWIN: KEY_LGUI
* KEY_RWIN: KEY_RGUI
* KEY_LMENU: KEY_LALT
* KEY_RMENU: KEY_RALT
* KEY_LBRACKET: KEY_LEFTBRACKET
* KEY_RBRACKET: KEY_RIGHTBRACKET
* KEY_NUMPADENTER: KEY_NUMPAD_ENTER
* KEY_DASH: KEY_MINUS

### BGT compatibility helper

You can `#include "bgt_compat.nvgt"`, which implements a lot of aliases to BGT-compatible functions and classes. However when doing this, please be aware of the following limitations:
* Using built-in functions may improve performance so this is more or less a stop-gap to get you up and running quickly; however if you wish for your code to just run, bgt_compat will certainly be of use.
* Please note you will not be able to use this script if you have disabled global variables.
* Since the screen reader internal functions no longer require you to specify a screen reader, the reader parameter is ignored.
* The hardware_only parameter of generate_computer_id is ignored.

## NVGT Improvements Over BGT

While porting your game, consider taking advantage of NVGT's new features and improvements:

### Cross-Platform Support

NVGT can compile games for Windows, macOS, Linux, Android, and iOS from a single codebase. BGT was Windows-only.

### Modern Audio Engine

NVGT uses the Bass audio library with built-in support for:
* 3D positional audio
* Audio effects (reverb, filters, etc.)
* More audio formats
* Better streaming and preloading

### Enhanced AngelScript

NVGT uses a newer version of AngelScript with features like:
* Mixins for code reuse
* Better template support
* More math functions
* Improved string handling

### New Built-in Features

* **Physics:** Box2D physics integration
* **Networking:** Modern networking with UDP support
* **Pathfinding:** Built-in A* pathfinder with 3D support
* **Profiling:** Built-in performance profiler
* **JSON/INI:** Native JSON and INI file support
* **Encryption:** Modern AES encryption
* **Compression:** Built-in compression support

### Better Compilation

* Faster compilation times
* Better error messages
* Asset bundling and encryption
* Multiple pack file support

## Common Migration Issues

### Timing Differences

NVGT may run faster than BGT on modern hardware. If your game has timing-sensitive code (animations, game loops), you may need to adjust delays or use delta-time calculations:

```NVGT
// Instead of fixed waits
wait(16);  // May feel different in NVGT

// Use delta time for consistent behavior
timer frame_timer;
while (game_running) {
    float delta = frame_timer.elapsed / 1000.0;
    frame_timer.restart();
    
    update_game(delta);
    wait(5);
}
```

### Array Length Syntax

This is the most common syntax error when porting:

```NVGT
// BGT style (will not compile)
int count = my_array.length;

// NVGT style
int count = my_array.length();
```

### Handle vs Value Types

Some types that were reference types in BGT are value types in NVGT:

```NVGT
// NVGT value types (no @ handle)
vector pos(1, 2, 3);     // Not vector@
quaternion rot;          // Not quaternion@
```

### Registry Settings

BGT's settings object wrote to the Windows registry. NVGT's replacement writes to configuration files:

```NVGT
#include "settings.nvgt"

// Works similarly to BGT, but writes to files
settings config;
config.write_string("player", "name", "John");
string name = config.read_string("player", "name", "Guest");
```

### Include File Changes

Some BGT includes have been renamed or reorganized:

| BGT Include | NVGT Include |
|-------------|--------------|
| dynamic_menu.bgt | bgt_dynamic_menu.nvgt |
| (new) | menu.nvgt |
| (new) | form.nvgt |
| (new) | settings.nvgt |

## Testing Your Port

After porting, thoroughly test:

1. **All input:** Keyboard, joystick, special keys
2. **All sounds:** Loading, streaming, 3D positioning
3. **Game logic:** Timing, collisions, scoring
4. **Save/load:** File operations, serialization
5. **Network:** If applicable, test multiplayer
6. **Edge cases:** Error handling, boundary conditions

Consider running the NVGT profiler to identify any performance issues:

```NVGT
start_profiling();
// ... run your game ...
stop_profiling();
string results = generate_profile();
// Save or display results
```
