# get_key_character
Returns the character that a key types in the keyboard layout of the user.

`string get_key_character(int key, bool command = false);`

## Arguments:
* int key: the key code to look up, one of the values in the `key_code` enum.
* bool command = false: if true, keys that type something else than a Latin letter or a digit give the one that commands use, see the remarks.

## Returns:
string: the character that the key types without shift or other modifiers, or an empty string if the key doesn't type a visible character or the code is invalid.

## Remarks:
The codes in the `key_code` enum describe positions on a US keyboard. On a French keyboard, the key with the code `KEY_Q` types an a. This is right for keys that belong together because of their positions, such as the ones for walking, but wrong for commands that are named after a letter, such as control+a. For these, look for the key that types the letter.

With command set to true, a letter key gives the Latin letter that it has on a US keyboard if no key of the layout types this letter, as in a Cyrillic or Greek layout, and the keys of the digit row always give digits, which need shift on a French keyboard. Latin letters are still those of the user's layout.

The input system must be running, so show a window first.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Press control and the letter s to save, or escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		bool control = key_down(KEY_LCTRL) or key_down(KEY_RCTRL);
		for (int key = KEY_A; control and key <= KEY_Z; key++) {
			if (get_key_character(key, true) == "s" and key_pressed(key)) screen_reader_output("Saved.", true);
		}
	}
}
```
