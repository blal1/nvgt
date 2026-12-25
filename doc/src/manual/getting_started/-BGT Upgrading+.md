# Upgrading From BGT

BGT, the Blastbay Gaming Toolkit, is the engine that inspired NVGT after its development ended. NVGT uses the same scripting language, AngelScript, in a much newer version, and many of its functions and objects have the same names and behave the same way. This page explains how to bring a BGT game to NVGT and goes through everything that BGT offered, telling you what became of it.

If you have never used BGT, skip this page and read Fresh Start instead.

NVGT is not endorsed by BGT's developer and contains none of BGT's source code. The only things the two have in common are some include files that were released under the zlib license, such as audio_form, dynamic_menu and sound_pool, which NVGT ships in improved versions.

## Quick Start Migration Checklist

1. Copy your project, so that the BGT version stays intact, and rename the scripts from .bgt to .nvgt. The extension isn't checked, but editors and the file associations rely on it.
2. Add `#include "bgt_compat.nvgt"` at the top of the main script. It provides most of the BGT functions and constants that have a new name.
3. Change the names of the BGT includes. See Include Files below.
4. Replace `#include "pack.dat"` for pack files with `#pragma embed "pack.dat"`. Recreate the packs with NVGT, because it can't read those made by BGT.
5. Add the word `property` to the get_ and set_ methods of your classes that you use like properties, as in `int get_health() property { ... }`.
6. Rename variables called `var`, which is now the name of a type.
7. Compile with warnings shown, `nvgt -w 1 mygame.nvgt`, and work through the messages with the help of the lists below.
8. Look for things that compile but behave differently. They are collected under Changes That The Compiler Does Not Report.
9. Play the game from beginning to end, first from source and then as a compiled program.

This is what a small program looks like after steps 1 and 2. Nothing else had to be changed:

```NVGT
#include "bgt_compat.nvgt"
void main() {
	show_game_window("Migration test");
	int number = random(1, 6);
	screen_reader_speak(NVDA, "You rolled " + number + ". Press enter to roll again or escape to exit.");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_RETURN) or key_pressed(KEY_NUMPADENTER)) {
			number = random(1, 6);
			screen_reader_speak_interrupt(NVDA, "You rolled " + number);
		}
	}
}
```

Once the game works, you can replace the old names little by little and finally remove the include. This isn't required.

## BGT compatibility helper

The include `bgt_compat.nvgt` defines the BGT names that NVGT doesn't have itself. In the lists below, "compat" means that the name works if you include it. Its own page, BGT Compatibility Layer, documents each function. The includes bgt_dynamic_menu.nvgt and soundtrack.nvgt include it automatically, and it includes settings.nvgt and instance.nvgt in turn, so the `settings` and `instance` objects are available too.

## Changes That The Compiler Does Not Report

These are the most important differences, because the script compiles and then does something else.

* Mouse buttons are numbered from 1, not from 0: 1 is left, 2 is middle and 3 is right.
* The joystick axes go from 0 to 65535 with the center at 32768. In BGT they went from -1000 to 1000 with the center at 0.
* `DATE_WEEKDAY` is 1 for Sunday to 7 for Saturday, and the weekday of a `calendar` is 0 for Sunday to 6 for Saturday. In BGT, both were 1 for Monday to 7 for Sunday. The function `bgt_weekday` of the compatibility include returns BGT's number, for today or for a `calendar` that you pass.
* The `DIRECTORY_` constants end with a slash; in BGT they never did. `DIRECTORY_APPDATA + "/mygame"` still works because two slashes in a row are accepted, but a comparison with another path may not.
* `assert` throws an exception when the condition is false, also in release builds.
* The third argument of `settings.setup` was `all_users`. It is now `local_path`, which puts the file in the current directory instead of the user's preferences directory. In a normal game it should be false.
* The value of the key constants is different, so key bindings saved as numbers by the BGT version are wrong.
* Mathematical functions return special values instead of 0 for impossible input: `sqrt(-1)` is not a number, `log(0)` is negative infinity.
* `character_to_ascii` returns an unsigned value and can't return -1 for an empty string.
* `string_to_hex` returns lower case letters.
* `url_encode` leaves characters that have a meaning in URLs, such as `&` and `=`, as they are. If you encode one value of a query, pass them as the second argument: `url_encode(value, "&=+/?#")`.
* `directory_delete` deletes a directory with everything in it. Pass false as the second argument to only delete empty directories.
* `calendar.diff_days` and the other diff methods return whole numbers without a sign, except `diff_years`. To know which date is first, compare the objects with `<`.
* `get` of a dictionary changes the variable even if the key doesn't exist: a number becomes 0 and a string empty. In BGT the variable kept its value. If it holds a default that you want to keep, pass it a second time, as in `settings.get("volume", volume, volume)`.
* `get_keys` of a dictionary returns the keys in no particular order. If you relied on the order, sort them or keep an array.
* `force` changes the elapsed time of a timer but leaves a paused timer paused. In BGT it also resumed the timer. Call `resume` after it, or `restart`, which does both things: it sets the time to 0 and lets the timer run.
* `calendar.set` throws an exception if the date is impossible, for example month 13, and otherwise returns the calendar itself. In BGT it returned false.
* `add_years` on February 29 gives February 28 if the new year has no such day. In BGT the result was March 1.
* `find_files("")` and `find_directories("")` find nothing. BGT treated the empty text like `"*"`, so pass the asterisk yourself.
* `get_characters` returns UTF-8, so an accented letter is longer than one byte.
* A sound's default volume scale is the same, 0 to -100, but `position`, `length` and the timer's `elapsed` are whole numbers, and a time before zero can't be represented in the first two. In `sound.length - 5000`, the result for a sound shorter than 5 seconds is a huge number.
* Reading beyond the end of an array throws the exception "Index out of bounds", and an exception that isn't caught ends the script.

## Language Changes

NVGT follows AngelScript as documented in the AngelScript Language Reference in this manual. Coming from BGT, you will notice the following.

* A method is only usable as a property if it is declared with the word `property` at its end.
* A function can return an array as `int[]@`, a handle, which avoids copying it. Most engine functions that returned an array now return a handle to one. `string[] files = find_files("*.wav");` continues to work and copies the result; `string[]@ files = ...` does not copy.
* `var` is a type that can hold any value. `auto` lets the compiler choose the type of a variable. Neither can be used as a name.
* `long`, `ulong`, `short` and `ushort` don't exist, but the compatibility include defines them with the sizes they had. NVGT's own names are `int`, `uint`, `int16`, `uint16`, and `int64` and `uint64` for large numbers.
* You can now use `foreach` loops, anonymous functions, `try` and `catch`, interfaces, mixin classes, namespaces, dictionaries with `[]` and named arguments. None of this is needed to migrate, but it makes new code shorter.

For example, a dictionary can now be read like this:

```NVGT
#pragma console
void main() {
	dictionary scores = {{"Alice", 120}, {"Bob", 95}};
	scores["Carol"] = 140;
	string[]@ names = scores.get_keys();
	names.sort_ascending();
	for (uint i = 0; i < names.length(); i++) println(names[i] + ": " + int(scores[names[i]]));
}
```

## Include Files

* form.bgt is form.nvgt, with the same class `audio_form`. For new forms, audio_ui.nvgt is recommended.
* dynamic_menu.bgt is bgt_dynamic_menu.nvgt, with the same class `dynamic_menu`. For new menus use menu.nvgt, which has a class `menu` with more features.
* sound_pool.bgt is sound_pool.nvgt.
* logger.bgt, number_speaker.bgt and soundtrack.bgt are logger.nvgt, number_speaker.nvgt and soundtrack.nvgt.
* sound_positioning.bgt and finance.bgt don't exist. Replacements are given under Helper Functions Without an Equivalent.

## Global Functions

### Sound

* get_sound_master_volume: the same, returns a float.
* set_sound_master_volume: the same scale, 0 to -100, but returns nothing.
* set_sound_storage, get_sound_storage, set_sound_decryption_key: compat. NVGT itself has `sound_default_pack`, to which you assign an open pack, and `sound_default_decryption_key`. In a new program this looks as follows:

```NVGT
pack_file game_sounds;
void main() {
	if (!game_sounds.open("sounds.dat", "my secret key")) {
		alert("Error", "The file sounds.dat is missing or damaged.");
		exit(1);
	}
	@sound_default_pack = game_sounds;
	sound s;
	if (s.load("start.ogg")) s.play_wait();
}
```

* list_sound_devices: compat, now the array `sound_output_devices`.
* open_sound_device: assign the index in that array to `sound_output_device`, or -1 for the default device.

### Debugging

* assert: the same name, see above. A text to show can be given as a second argument.
* generate_profile: returns the text instead of writing it to a file. Compat adds the version that takes a filename.
* get_call_stack, get_call_stack_size: the same.
* get_last_error: exists, but hardly any function sets it. The only value you will see is -12 after the user cancelled an input box. For other functions check the return value, and for sounds `SOUNDSYSTEM_LAST_ERROR_TEXT`.
* get_last_error_text: compat, always returns an empty string.
* set_error_output: gone. Errors are written to the console if there is one, otherwise shown in a window. To log errors yourself, enclose your main function in `try` and `catch`.
* start_profiling, stop_profiling: the same, return nothing.

### Files and Directories

* directory_create, directory_exists, file_delete, file_exists: the same.
* directory_delete: see above.
* file_copy: the same.
* find_files, find_directories: the same, return a handle.

There are also `file_get_contents` and `file_put_contents`, which read or write a whole file in one call.

### Internet

* url_decode: the same, with an option for plus signs.
* url_encode: see above.
* url_get, url_post: the same, but they can also give you the complete response through an optional last argument. They block the script until the answer is there, so use the `http` object if the game should keep running.

### Mathematics

* absolute: compat, now `abs`.
* arc_cosine, arc_sine, arc_tangent: compat, now `acos`, `asin`, `atan`.
* ceiling: compat, now `ceil`.
* cosine, sine, tangent: compat, now `cos`, `sin`, `tan`. Angles are in radians.
* exponent: compat, now `exp`.
* floor, log, log10, round: the same.
* power: compat, now `pow`, or the operator `**`.
* random, random_get_state, random_set_state: the same names. The generator is another one, so a state saved by BGT is not usable and the same seed gives other numbers.
* square_root: compat, now `sqrt`.

### System and Window

* clipboard_copy_text, clipboard_read_text: compat, now `clipboard_set_text`, `clipboard_get_text`.
* exit: the same, with an optional exit code.
* garbage_collect: the same, with an optional argument.
* hide_game_window, is_game_window_active, show_game_window: compat, now `hide_window`, `is_window_active`, `show_window`. `show_window` returns a window object instead of a boolean.
* is_admin: gone.
* read_environment_variable: the same.
* run: the same, plus a version that returns a `process` object, with which you can read the output of a program.
* wait: the same. As in BGT, it must be called regularly so that the window stays responsive and input is received.

### Security

* file_encrypt, file_decrypt, file_hash: compat. The NVGT way is `asset_encryptor` and `asset_decryptor`, and the hash functions for strings.
* generate_computer_id: compat, now `generate_system_fingerprint`. The argument `hardware_only` is ignored, and the result differs from BGT's, so registration keys tied to a computer must be issued again.
* string_encrypt, string_decrypt: compat, now `string_aes_encrypt`, `string_aes_decrypt`. Data encrypted by BGT can't be decrypted. `string_decrypt` with a wrong key can sometimes return garbage rather than an empty string, so check the content, or use `string_encrypt_authenticated` for new data.
* string_hash: compat, now `string_hash_sha256` and `string_hash_sha512`.

### Serialization

* serialize: compat, now the method `serialize` of the dictionary.
* deserialize: the same name. Data serialized by BGT is not compatible.

### Input and Output

* alert: the same, returns the button that was pressed.
* question: the same: 1 is yes, 2 is no. If you pass true as the third argument there is also a cancel button.
* input_box: the same, with an optional default text.
* get_characters, key_down, key_pressed, key_released, key_up, keys_down, keys_pressed, keys_released: the same.
* keys_up: gone. Test single keys with `key_up`.
* force_key_down, force_key_up, reset_forced_key, reset_all_forced_keys: the same. If you only want to imitate a key press, `simulate_key_down` and `simulate_key_up` leave the key under the control of the player.
* install_keyhook, uninstall_keyhook: the same on Windows. On other systems, install_keyhook returns false.
* mouse_down, mouse_pressed: the same names, other button numbers.
* mouse_update, MOUSE_X, MOUSE_Y, MOUSE_Z: the same: the constants hold the movement since the last update. The position in the window is in MOUSE_ABSOLUTE_X and MOUSE_ABSOLUTE_Y. The mouse isn't captured by the window unless you set `mouse_relative_mode` or `mouse_grab` to true.
* screen_reader_is_running: compat, now `screen_reader_detect`, which returns the name of the active screen reader.
* screen_reader_speak, screen_reader_speak_interrupt: compat; the first argument, the number of the screen reader, is ignored. NVGT has a single `screen_reader_speak(text, interrupt)`, which speaks with whatever screen reader is running. `screen_reader_output` also shows the text in braille.
* screen_reader_stop_speech: compat, now `screen_reader_silence`.
* screen_reader_set_library_path, screen_reader_unload_library: gone and not needed.

If you make several calls for different screen readers one after the other, as many BGT games do, keep only one of them, or everything is said several times.

### Strings

* ascii_to_character, character_to_ascii: the same.
* hex_to_string, string_to_hex: the same.
* number_to_hex_string: compat, now `format_int(number, "H")`, or "h" for lower case letters.
* number_to_words: the same, for whole numbers.
* string_base64_encode, string_base64_decode: the same, with options.
* string_compress, string_decompress: compat, now `string_deflate` and `string_inflate`.
* string_distance: the same, with optional costs.
* string_split: compat, now the method `split`.
* string_to_number: compat, now `parse_int` or `parse_float`. The compatibility function also accepts a plus sign in front of the number, as in BGT, while `parse_float` gives 0 for it.

The following are provided by compat, and became methods of the string:

* string_contains: `text.find(search)`. The compat version can search for a later occurrence; the method takes the position from which to search instead.
* string_is_alphabetic, string_is_alphanumeric, string_is_digits: `is_alphabetic`, `is_alphanumeric`, `is_digits`.
* string_is_lower_case, string_is_upper_case: `is_lower`, `is_upper`.
* string_left(text, n): `text.substr(0, n)`.
* string_len: `length`.
* string_mid(text, start, n): `text.substr(start - 1, n)`. BGT counted from 1, methods count from 0. With a count below 0 you get the rest of the text, also from the compat version, where BGT gave an empty string.
* string_replace: `replace`.
* string_reverse: `reverse_bytes`, or `reverse` if the text may contain accented letters.
* string_right(text, n): `text.slice(-n)`.
* string_to_lower_case, string_to_upper_case: `lower`, `upper`.
* string_trim_left(text, n): `text.substr(n)`.
* string_trim_right(text, n): `text.substr(0, text.length() - n)`, provided that the text has at least n characters.

## Objects

Methods that aren't mentioned have the same name and purpose.

A few functions and methods that returned true or false in BGT return nothing now, because they can't fail: `wait`, `mouse_update`, `uninstall_keyhook`, `start_profiling`, `stop_profiling`, `set_sound_master_volume`, `assert`, `set` and `delete_all` of a dictionary, `force` and `restart` of a timer, `reset` of a calendar and of a tone_synth, and `destroy` and `set_bandwidth_limits` of a network. If your script tests the result, as in `if (!data.set("score", 5))`, the compiler reports it. Remove the test and keep the call.

* array: `get_size` is gone; use `length()`, or `size()`. `sort_ascending` and `sort_descending` can be called without arguments. `sort` sorts with a comparison function of your own.
* calendar: see above for `weekday` and the diff methods. `reset` returns nothing.
* combination: the same, and it can also generate combinations of several sizes.
* dictionary: the same, plus access with `[]`.
* file: `reached_end` is now `eof` and `position` is now `pos`. Reading with `read()` without an argument returns everything up to the end.
* http: replaced by a different object. `get` and `post` only start the request and return whether that worked. `running` and `complete` tell the state, `progress` is a number from 0 to 1, or -1 if the server didn't say how much it sends, `request` returns the text received since it was last called, `status_code` replaces `return_code`, and `response_headers` replaces `headers`. For `get_headers`, which asked only for the headers of an address, use `head`.
* instance: in instance.nvgt, which compat includes. Same property `is_already_running`.
* joystick: only devices that are recognized as gamepads are found. The buttons have a fixed meaning, which is listed in Key Codes and Constants, and the directional pad is usually reported as four buttons rather than as a point of view control. `x` and `y` are the left stick, `r_x` and `r_y` the right stick, `slider_1` and `slider_2` the triggers. `pov_1` to `pov_4` contain a combination of 1 for up, 2 for right, 4 for down and 8 for left instead of an angle. The velocity, acceleration and force properties exist but don't deliver anything useful. New is vibration.
* library: `call` returns a `var` with the result instead of a dictionary.
* network: peer IDs are 64 bit, so store them in `uint64` variables. `request` returns a handle: write `const network_event@ e = net.request();`. A lost connection is still an `event_disconnect` unless you ask for the more precise event. Programs made with BGT and NVGT should not be expected to talk to each other.
* pack_file: `open` and `create` take an optional key for encryption, `get_file` returns a `datastream`. The format is different from BGT's.
* pathfinder: `create_map`, `destroy_map` and `active` are gone, because no map size is needed. Your callback must therefore refuse positions outside of the map itself, by returning 10. The old callback with 5 parameters is accepted, but only if the pathfinder was created without a cache: `pathfinder finder(1024, false);`.
* settings: in settings.nvgt, which compat includes. It writes a file instead of using the Windows registry, by default in INI format, and can also store booleans. Values stored by the BGT version of your game are not found. Setting a value again only needs `write_number` or `write_string`.
* sound: `load_from_memory` is now `load_memory`. `pitch_lower_limit` always returns 0. `sample_rate`, `channels` and `bits` are gone; call `get_data_format`. `load` decodes the whole file into memory and returns before this is finished; `stream` reads the file while playing, which is good for long music.
* string: `get_size` is gone; use `length()`.
* timer: `restart`, `pause`, `resume`, `running` and `elapsed` are the same. `force` is the same for a running timer, see above for a paused one. `elapsed` can be assigned to. The constructor can take the initial time and the unit, for example seconds.
* tone_synth: the reverb properties are gone, and the frequency methods take one number instead of a text with several.
* tts_voice: `refresh_voice_list` is now `refresh`, and `active` is gone. `rate`, `pitch` and `volume` have the same scales.
* vector: the same with many more operations.

The classes of the helper layer, `audio_form`, `dynamic_menu`, `logger`, `number_speaker`, `sound_pool` and `soundtrack`, have all the methods they had in BGT. Two details need attention:

* In `sound_pool`, `play_extended_2d` has an additional argument, `rotation`, after the position of the sound. Pass 0 to keep the old behavior.
* In `number_speaker` and `sound_pool`, sounds can be taken from a pack that you set with the `pack` and `pack_file` property respectively.

## Constants

* `DATE_YEAR`, `DATE_MONTH`, `DATE_MONTH_NAME`, `DATE_DAY`, `DATE_WEEKDAY_NAME`, `TIME_HOUR`, `TIME_MINUTE`, `TIME_SECOND`, `TIME_STAMP`, `TIME_SYSTEM_RUNNING_MILLISECONDS`: the same. `DATE_WEEKDAY`: see above.
* `DIRECTORY_APPDATA`, `DIRECTORY_COMMON_APPDATA`, `DIRECTORY_LOCAL_APPDATA`, `DIRECTORY_TEMP`: the same with a slash at the end.
* `DIRECTORY_MY_DOCUMENTS`: compat, without a slash at the end. It is the directory Documents in the user's home directory, which is not the right one if the user moved their documents elsewhere.
* `DIRECTORY_DESKTOP` and `DIRECTORY_DESKTOP_VIRTUAL`: compat, but empty.
* `SCRIPT_COMPILED`, `SCRIPT_CURRENT_LINE`, `SCRIPT_CURRENT_FUNCTION`, `SCRIPT_EXECUTABLE`: the same. `script_current_file` is now written `SCRIPT_CURRENT_FILE`.
* `COMMAND_LINE`: the same, and also filled when running from source. `ARGS` is an array with the single arguments.
* `BGT_VERSION`, `BGT_REVISION`: use `NVGT_VERSION`, a string, or `NVGT_VERSION_MAJOR`, `NVGT_VERSION_MINOR` and `NVGT_VERSION_PATCH`, which are numbers.
* `JAWS`, `WINDOW_EYES`, `SYSTEM_ACCESS`, `NVDA`: compat.

### Key Constants

Letters, digits, function keys, arrows and most others are the same. These have a new name, and the old one is in compat:

* KEY_PRIOR and KEY_NEXT: KEY_PAGEUP and KEY_PAGEDOWN
* KEY_LCONTROL and KEY_RCONTROL: KEY_LCTRL and KEY_RCTRL
* KEY_LMENU and KEY_RMENU: KEY_LALT and KEY_RALT
* KEY_LWIN and KEY_RWIN: KEY_LGUI and KEY_RGUI
* KEY_APPS: KEY_APPLICATION
* KEY_LBRACKET and KEY_RBRACKET: KEY_LEFTBRACKET and KEY_RIGHTBRACKET
* KEY_CAPITAL, KEY_NUMLOCK and KEY_SCROLL: KEY_CAPSLOCK, KEY_NUMLOCKCLEAR and KEY_SCROLLLOCK
* KEY_NUMPAD0 to KEY_NUMPAD9: KEY_NUMPAD_0 to KEY_NUMPAD_9
* KEY_NUMPADENTER: KEY_NUMPAD_ENTER
* KEY_ADD, KEY_SUBTRACT, KEY_MULTIPLY, KEY_DIVIDE and KEY_DECIMAL: KEY_NUMPAD_PLUS, KEY_NUMPAD_MINUS, KEY_NUMPAD_MULTIPLY, KEY_NUMPAD_DIVIDE and KEY_NUMPAD_PERIOD
* KEY_NUMPADCOMMA and KEY_NUMPADEQUALS: KEY_NUMPAD_COMMA and KEY_NUMPAD_EQUALS
* KEY_SYSRQ: KEY_SYSREQ
* KEY_PLAYPAUSE, KEY_MEDIASTOP, KEY_PREVTRACK, KEY_NEXTTRACK and KEY_MEDIASELECT: KEY_MEDIA_PLAY, KEY_MEDIA_STOP, KEY_MEDIA_PREVIOUS_TRACK, KEY_MEDIA_NEXT_TRACK and KEY_MEDIA_SELECT
* KEY_WEBHOME, KEY_WEBSEARCH, KEY_WEBFAVORITES, KEY_WEBREFRESH, KEY_WEBSTOP, KEY_WEBFORWARD and KEY_WEBBACK: KEY_AC_HOME, KEY_AC_SEARCH, KEY_AC_BOOKMARKS, KEY_AC_REFRESH, KEY_AC_STOP, KEY_AC_FORWARD and KEY_AC_BACK

These names have no version in compat, so a script that uses them must be changed:

* KEY_OEM_102, the additional key beside the left shift key of many European keyboards: KEY_NONUSBACKSLASH.
* KEY_KANA, KEY_KANJI, KEY_CONVERT, KEY_NOCONVERT, KEY_YEN, KEY_ABNT_C1, KEY_ABNT_C2 and KEY_AX, found on Japanese and Brazilian keyboards: look among KEY_INTERNATIONAL1 to KEY_INTERNATIONAL9 and KEY_LANG1 to KEY_LANG9. Print what `keys_pressed` returns to learn which one a key is.
* KEY_CALCULATOR, KEY_MAIL, KEY_MYCOMPUTER, KEY_WAKE, KEY_AT, KEY_COLON, KEY_UNDERLINE and KEY_UNLABELED: gone.

The complete list, including the media keys, is in Key Codes and Constants.

## Helper Functions Without an Equivalent

The functions of sound_positioning.bgt can be replaced by the `sound_pool`, or by the 3D positioning of the sound object itself. If you prefer to keep your code as it is, add these functions to your project:

```NVGT
void position_sound_custom_2d(sound@ handle, float listener_x, float listener_y, float source_x, float source_y, float pan_step, float volume_step, float behind_pitch_decrease, float start_pan, float start_volume, float start_pitch) {
	float delta_x = source_x - listener_x;
	float delta_y = source_y - listener_y;
	handle.pan = clamp(start_pan + delta_x * pan_step, -100.0f, 100.0f);
	handle.volume = clamp(start_volume - (abs(delta_x) + abs(delta_y)) * volume_step, -100.0f, 0.0f);
	handle.pitch = delta_y < 0 ? start_pitch - behind_pitch_decrease : start_pitch;
}
void position_sound_2d(sound@ handle, float listener_x, float listener_y, float source_x, float source_y, float pan_step, float volume_step, float behind_pitch_decrease) {
	position_sound_custom_2d(handle, listener_x, listener_y, source_x, source_y, pan_step, volume_step, behind_pitch_decrease, 0, 0, 100);
}
void position_sound_custom_1d(sound@ handle, float listener_x, float source_x, float pan_step, float volume_step, float start_pan, float start_volume) {
	position_sound_custom_2d(handle, listener_x, 0, source_x, 0, pan_step, volume_step, 0, start_pan, start_volume, handle.pitch);
}
void position_sound_1d(sound@ handle, float listener_x, float source_x, float pan_step, float volume_step) {
	position_sound_custom_1d(handle, listener_x, source_x, pan_step, volume_step, 0, 0);
}
```

`convert_to_currency` from finance.bgt turned an amount in the smallest unit into text. This does the same:

```NVGT
#pragma console
string convert_to_currency(int number, const string&in currency_symbol) {
	if (number < 0) return "";
	return currency_symbol + (number / 100) + "." + format_int(number % 100, "0", 2);
}
void main() {
	println(convert_to_currency(150, "$")); // $1.50
	println(convert_to_currency(1205, "$")); // $12.05
}
```

## Compiling

NVGT compiles for other systems than Windows, and by default produces a zip file with everything the game needs, rather than one executable. List the files to include with `#pragma asset`, for example `#pragma asset "sounds.dat"`. If you only want the executable, set the option `build.windows_bundle` to 0 as explained in Toolkit Configuration. In that case you must supply the libraries from the lib folder that your game uses.

Several packs can be embedded in one executable. Open one by its name with an asterisk in front, for example `*sounds.dat`. A single asterisk, as used in BGT, opens the first pack that was embedded, in the order of the `#pragma embed` lines. An empty name never opens an embedded pack.

## Common Migration Issues

### A name can't be found

The message "No matching symbol" or "No matching signatures" names the function. Search for it on this page. If the name exists but the signature doesn't match, NVGT lists the versions that it knows, and usually a converted argument is all that is needed.

### Something is not a member of a class

If you access `player.health` and the class has a method `get_health`, add `property` after its parentheses.

### No sound

Check the return value of `load`. A pack made by BGT can't be opened; the sound files must be packed again. File names inside packs, and on Linux, Android and usually iOS also those on disk, are case sensitive, so "Step1.WAV" and "step1.wav" are different files.

### A frozen window

Every loop that waits for the player must call `wait`, typically with 5. This was the same in BGT.

### Saved games

Files that your BGT game wrote with `serialize` or `string_encrypt` can't be read by NVGT, and settings in the registry aren't found. If your players have progress to keep, release a last BGT version that exports it as plain text, one value per line, and read that file in the new version.

## Testing Your Port

* Test each sound category: a sound that can't be loaded is silent, it does not produce an error.
* Test timers and speeds on a fast and on a slow computer.
* Test the menus and forms with the screen reader that you use and with another one, and with none running.
* Test the first start without a settings file, and the second one with it.
* Test the compiled version on a computer without NVGT.
