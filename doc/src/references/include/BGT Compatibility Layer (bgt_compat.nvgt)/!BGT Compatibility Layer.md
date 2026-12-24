# BGT Compatibility Layer
This include defines the names of BGT that NVGT itself doesn't have, so that an old BGT game needs fewer changes. Most of the functions only call the NVGT function with the new name. This page lists everything that the include defines and what to use instead in new code.

It only covers what differs. BGT functions that NVGT has under the same name, such as `random`, `wait` or `key_pressed`, need no include. The page Upgrading From BGT explains the whole process of moving a game to NVGT.

```NVGT
#include "bgt_compat.nvgt"

void main() {
	show_game_window("Compatibility test");
	string text = string_to_upper_case(string_left("welcome back", 7));
	screen_reader_speak(NVDA, text);
	while (!key_pressed(KEY_ESCAPE)) wait(5);
}
```

The file includes settings.nvgt and instance.nvgt, because BGT had the `settings` and `instance` objects built in.

## Type names
BGT followed an older AngelScript, whose type names are defined here again:
* `long`: a 32 bit `int`, as it was in BGT. Numbers above 2147483647 don't fit. Use `int64` for those.
* `ulong`: `uint`.
* `short`: `int16`.
* `ushort`: `uint16`.

## Key constants
These are constants of type uint. The new name is after the colon.
* KEY_PRIOR: KEY_PAGEUP.
* KEY_NEXT: KEY_PAGEDOWN.
* KEY_LCONTROL: KEY_LCTRL.
* KEY_RCONTROL: KEY_RCTRL.
* KEY_LWIN: KEY_LGUI.
* KEY_RWIN: KEY_RGUI.
* KEY_LMENU: KEY_LALT.
* KEY_RMENU: KEY_RALT.
* KEY_LBRACKET: KEY_LEFTBRACKET.
* KEY_RBRACKET: KEY_RIGHTBRACKET.
* KEY_DASH: KEY_MINUS.
* KEY_CAPITAL: KEY_CAPSLOCK.
* KEY_SCROLL: KEY_SCROLLLOCK.
* KEY_NUMLOCK: KEY_NUMLOCKCLEAR.
* KEY_APPS: KEY_APPLICATION.
* KEY_SYSRQ: KEY_SYSREQ.

On the number pad:
* KEY_NUMPAD0 to KEY_NUMPAD9: KEY_NUMPAD_0 to KEY_NUMPAD_9.
* KEY_NUMPADENTER: KEY_NUMPAD_ENTER.
* KEY_NUMPADCOMMA: KEY_NUMPAD_COMMA.
* KEY_NUMPADEQUALS: KEY_NUMPAD_EQUALS.
* KEY_DECIMAL: KEY_NUMPAD_PERIOD.
* KEY_ADD: KEY_NUMPAD_PLUS.
* KEY_SUBTRACT: KEY_NUMPAD_MINUS.
* KEY_MULTIPLY: KEY_NUMPAD_MULTIPLY.
* KEY_DIVIDE: KEY_NUMPAD_DIVIDE.

Media and browser keys:
* KEY_PLAYPAUSE: KEY_MEDIA_PLAY.
* KEY_MEDIASTOP: KEY_MEDIA_STOP.
* KEY_PREVTRACK: KEY_MEDIA_PREVIOUS_TRACK.
* KEY_NEXTTRACK: KEY_MEDIA_NEXT_TRACK.
* KEY_MEDIASELECT: KEY_MEDIA_SELECT.
* KEY_WEBHOME: KEY_AC_HOME.
* KEY_WEBSEARCH: KEY_AC_SEARCH.
* KEY_WEBFAVORITES: KEY_AC_BOOKMARKS.
* KEY_WEBREFRESH: KEY_AC_REFRESH.
* KEY_WEBSTOP: KEY_AC_STOP.
* KEY_WEBFORWARD: KEY_AC_FORWARD.
* KEY_WEBBACK: KEY_AC_BACK.

## Directory constants
* DIRECTORY_MY_DOCUMENTS: the directory Documents inside `DIRECTORY_HOME`. Unlike the DIRECTORY_ constants of NVGT, it doesn't end with a slash. The name is put together without asking the system, so it is wrong for a user who has moved the folder.
* DIRECTORY_DESKTOP and DIRECTORY_DESKTOP_VIRTUAL: these only exist so that a script compiles. Both are empty strings.

## Math functions
The new name is after the colon.
* `double absolute(double x)`: abs.
* `double cosine(double x)`: cos.
* `double sine(double x)`: sin.
* `double tangent(double x)`: tan.
* `double arc_cosine(double x)`: acos.
* `double arc_sine(double x)`: asin.
* `double arc_tangent(double x)`: atan.
* `double exponent(double x)`: exp.
* `double power(double x, double y)`: pow.
* `double square_root(double x)`: sqrt.
* `double ceiling(double x)`: ceil.
* `string number_to_hex_string(int64 number)`: format_int with the option "H", which gives upper case digits.

In code that runs very often, use the new names, which saves a function call each time.

## Date functions
* `int bgt_weekday(calendar@ date = null)`: the day of the week as BGT numbered it, from 1 for Monday to 7 for Sunday, for the given calendar object or for today.

`DATE_WEEKDAY` and the `weekday` property of the calendar keep NVGT's numbers even with this include, because a script can't replace a property of the engine: `DATE_WEEKDAY` is 1 for Sunday to 7 for Saturday, and `weekday` is 0 for Sunday to 6 for Saturday. In an old BGT script, write `bgt_weekday()` in place of `DATE_WEEKDAY` and `bgt_weekday(date)` in place of `date.weekday`.

## String functions
None of them change the string that you pass; they return a new one.
* `uint string_len(const string&in str)`: string.length. The number of bytes.
* `string string_replace(const string&in str, const string&in search, const string&in replace, bool replace_all)`: string.replace.
* `string string_left(const string&in str, uint count)`: string.substr. The first count characters.
* `string string_right(const string&in str, uint count)`: string.slice. The last count characters.
* `string string_trim_left(const string&in str, uint count)`: string.substr. The string without its first count characters.
* `string string_trim_right(const string&in str, uint count)`: string.slice. The string without its last count characters, or an empty string if it isn't longer than that.
* `string string_mid(const string&in str, uint start, int count)`: string.substr. Here the first character has position 1, while string.substr counts from 0. A negative count returns the rest of the string, where BGT returned an empty one.
* `bool string_is_lower_case(const string&in str)`: string.is_lower.
* `bool string_is_upper_case(const string&in str)`: string.is_upper.
* `bool string_is_alphabetic(const string&in str)`: string.is_alphabetic.
* `bool string_is_digits(const string&in str)`: string.is_digits.
* `bool string_is_alphanumeric(const string&in str)`: string.is_alphanumeric.
* `string string_reverse(const string&in str)`: string.reverse_bytes. This breaks letters that need more than one byte, such as accented ones. For text use string.reverse.
* `string string_to_lower_case(const string&in str)`: string.lower.
* `string string_to_upper_case(const string&in str)`: string.upper.
* `string[]@ string_split(const string&in str, const string&in delim, bool full = true)`: string.split.
* `int string_contains(const string&in str, const string&in search, int occurance = 1)`: string.find. The position of the given occurrence, counted from 0, or -1 if there are fewer occurrences.
* `double string_to_number(const string&in num)`: parse_double. White space and a plus sign in front of the number are ignored, while parse_double itself refuses a plus sign. Text that isn't a number results in 0.
* `string string_compress(string str)`: string_deflate.
* `string string_decompress(string str)`: string_inflate. It can't read data that BGT compressed.
* `string get_last_error_text()`: always returns an empty string. NVGT reports most errors through return values and exceptions.

```NVGT
#pragma console
#include "bgt_compat.nvgt"

void main() {
	string text = "The cat saw the other cat";
	println(string_mid(text, 5, 3)); // cat
	println(string_contains(text, "cat", 2)); // 22
	string[]@ words = string_split(text, " ");
	println(string_len(text) + " bytes, " + words.length() + " words");
}
```

## Screen reader functions
NVGT speaks through whichever screen reader is running, so the script doesn't need to choose one. The functions here accept the reader number of BGT and ignore it, except for screen_reader_is_running.

The constants are JAWS (1), WINDOW_EYES (2), SYSTEM_ACCESS (3) and NVDA (4).
* `bool screen_reader_is_running(int reader)`: true if the given screen reader is the one that NVGT uses at the moment. The new function is `screen_reader_detect`, which returns a name.
* `bool screen_reader_speak(int reader, const string&in text)`: speaks after anything that is already being said. The same as `screen_reader_speak(text, false)`.
* `bool screen_reader_speak_interrupt(int reader, const string&in text)`: speaks immediately. The same as `screen_reader_speak(text, true)`.
* `bool screen_reader_stop_speech(int reader)`: screen_reader_silence.

Note that the function of NVGT without a reader number interrupts by default, as in `screen_reader_speak(text)`.

An old script that tries each reader in turn finds nothing when the player uses a screen reader that BGT didn't know, such as Narrator, and then remains silent. Replace such a search with a single call of NVGT's `screen_reader_speak`.

## Window functions
* `bool show_game_window(const string&in title)`: show_window, which returns the window object instead of true.
* `bool hide_game_window()`: hide_window.
* `bool is_game_window_active()`: is_window_active.

## Clipboard functions
* `bool clipboard_copy_text(const string&in text)`: clipboard_set_text.
* `string clipboard_read_text()`: clipboard_get_text.

## Hashes and encryption
None of these functions can read data that was encrypted by BGT.
* `string string_hash(const string&in data, int algorithm, bool binary)`: string_hash_sha256 if algorithm is 1, string_hash_sha512 if it is 2. Any other number results in an empty string. If binary is false, the hash is returned in upper case hexadecimal, while the functions of NVGT use lower case.
* `string file_hash(const string&in filename, int algorithm, bool binary)`: the same for the contents of a file. Returns an empty string if the file can't be opened.
* `string string_encrypt(const string&in the_string, const string&in encryption_key)`: string_aes_encrypt. In new code use string_encrypt_authenticated.
* `string string_decrypt(const string&in the_string, const string&in encryption_key)`: string_aes_decrypt.
* `bool file_encrypt(const string&in input_file, const string&in output_file, string key)`: writes an encrypted copy of a file with an `asset_encryptor`. Returns false if one of the files can't be opened.
* `bool file_decrypt(const string&in input_file, const string&in output_file, string key)`: decrypts such a copy with an `asset_decryptor`. Returns false if one of the files can't be opened, the key is wrong, or the file wasn't made by file_encrypt.
* `string generate_computer_id(const string&in application_id, bool hardware_only)`: generate_system_fingerprint. The second argument is ignored. Don't expect the value that BGT returned for the same computer.

The input and output file must be different, and the whole file is loaded into memory.

```NVGT
#pragma console
#include "bgt_compat.nvgt"

void main() {
	file_put_contents("plain.txt", "The treasure is under the old oak.");
	if (!file_encrypt("plain.txt", "secret.dat", "my key")) {
		println("The file can't be encrypted.");
		return;
	}
	if (file_decrypt("secret.dat", "readable.txt", "my key")) println(file_get_contents("readable.txt"));
	if (!file_decrypt("secret.dat", "readable.txt", "another key")) println("The file can't be decrypted with this key.");
}
```

## Serialization
* `string serialize(dictionary@ the_data)`: dictionary.serialize. The opposite, `deserialize`, is built into NVGT.

## Sound devices
* `string[]@ list_sound_devices()`: a copy of the `sound_output_devices` array. To choose a device, assign its index to `sound_output_device`.

## Sound storage
In NVGT, the property `sound_default_pack` holds the pack from which sounds are loaded. These functions set it from a file name.
* `pack_file@ open_pack(const string&in filename, const string&in key = "", bool force_encryption = false)`: opens a pack and returns it, or null on failure. If it can't be opened with the key, it is tried without one, unless force_encryption is true.
* `bool set_sound_storage(const string&in filename, const string&in key = "", bool force_encryption = false, bool reset = false)`: opens a pack and loads all further sounds from it. Returns false if it can't be opened, in which case the previous pack stays in use. To load sounds from the disk again, pass an empty file name and set reset to true. In BGT the empty name was enough, but here it does nothing without reset and returns false.
* `string get_sound_storage()`: the name of the pack in use, or an empty string if there is none.
* `bool set_sound_decryption_key(const string&in key, bool force_encryption)`: sets `sound_default_decryption_key`, for sound files that are encrypted themselves. Always returns true, and force_encryption is ignored. The key of a pack is an argument of set_sound_storage instead.

If the script uses `#pragma plugin legacy_sound`, these functions work with the `pack` object of that plugin: their signatures are `pack@ open_pack(const string&in filename)` and `bool set_sound_storage(const string&in filename, bool reset = false)`, and set_sound_decryption_key does nothing.

```NVGT
#include "bgt_compat.nvgt"

void main() {
	if (!set_sound_storage("sounds.dat", "my secret key")) {
		alert("Error", "The file sounds.dat is missing or damaged.");
		return;
	}
	sound music;
	if (music.load("title.ogg")) music.play_wait();
	set_sound_storage("", reset: true); // From now on, load sounds from the disk.
}
```

The variable `sound_storage`, a string, belongs to these functions. Don't declare a global variable of this name yourself.

## Profiling
* `bool generate_profile(const string&in filename)`: writes the results of the profiler to a file. Returns false if there are none or the file can't be written. The function of NVGT without a file name returns them as a string. Unlike in BGT, the profiler keeps running until you call `stop_profiling`.
