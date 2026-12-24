# key_code
This is a complete list of possible keycodes in NVGT, as well as a short description of what they are. These are registered in the key_code enum, meaning you can use this type to pass any value listed here around. Functions such as `key_pressed()` take and return these values as an int, so you can store them in an int as well.

A key code describes the position of a key, named after what is printed there on a US keyboard, and not what the key types with the user's layout. On a French AZERTY keyboard, for example, KEY_Q is the key that types an a. This keeps groups of keys such as W, A, S and D together on every keyboard. To find out what the user typed, use `get_characters()` instead.

Some names differ from those in BGT, for example KEY_LMENU is KEY_LALT and KEY_PRIOR is KEY_PAGEUP here. The bgt_compat.nvgt include defines the old names.

## Letter keys
* KEY_UNKNOWN: unknown.
* KEY_A: the A key.
* KEY_B: the B key.
* KEY_C: the C key.
* KEY_D: the D key.
* KEY_E: the E key.
* KEY_F: the F key.
* KEY_G: the G key.
* KEY_H: the H key.
* KEY_I: the I key.
* KEY_J: the J key.
* KEY_K: the K key.
* KEY_L: the L key.
* KEY_M: the M key.
* KEY_N: the N key.
* KEY_O: the O key.
* KEY_P: the P key.
* KEY_Q: the Q key.
* KEY_R: the R key.
* KEY_S: the S key.
* KEY_T: the T key.
* KEY_U: the U key.
* KEY_V: the V key.
* KEY_W: the W key.
* KEY_X: the X key.
* KEY_Y: the Y key.
* KEY_Z: the Z key.

## Number keys
* KEY_1: the 1 key.
* KEY_2: the 2 key.
* KEY_3: the 3 key.
* KEY_4: the 4 key.
* KEY_5: the 5 key.
* KEY_6: the 6 key.
* KEY_7: the 7 key.
* KEY_8: the 8 key.
* KEY_9: the 9 key.
* KEY_0: the 0 key.

## Special keys
* KEY_RETURN: the Return (or enter) key.
* KEY_ESCAPE: the Escape key.
* KEY_BACK: the Backspace key.
* KEY_TAB: the Tab key.
* KEY_SPACE: the Space key.
* KEY_MINUS: the Minus (dash) key.
* KEY_EQUALS: the Equals key.
* KEY_LEFTBRACKET: the Left Bracket key.
* KEY_RIGHTBRACKET: the Right Bracket key.
* KEY_BACKSLASH: the Backslash key.
* KEY_NONUSHASH: the Non-US Hash key.
* KEY_SEMICOLON: the Semicolon key.
* KEY_APOSTROPHE: the Apostrophe key.
* KEY_GRAVE: the Grave key.
* KEY_COMMA: the Comma key.
* KEY_PERIOD: the Period key.
* KEY_SLASH: the Slash key.
* KEY_NONUSBACKSLASH: the extra key that many non-US keyboards have between the left shift key and Z.
* KEY_CAPSLOCK: the Caps Lock key.

## Function keys
* KEY_F1: the F1 key.
* KEY_F2: the F2 key.
* KEY_F3: the F3 key.
* KEY_F4: the F4 key.
* KEY_F5: the F5 key.
* KEY_F6: the F6 key.
* KEY_F7: the F7 key.
* KEY_F8: the F8 key.
* KEY_F9: the F9 key.
* KEY_F10: the F10 key.
* KEY_F11: the F11 key.
* KEY_F12: the F12 key.
* KEY_F13: the F13 key.
* KEY_F14: the F14 key.
* KEY_F15: the F15 key.
* KEY_F16: the F16 key.
* KEY_F17: the F17 key.
* KEY_F18: the F18 key.
* KEY_F19: the F19 key.
* KEY_F20: the F20 key.
* KEY_F21: the F21 key.
* KEY_F22: the F22 key.
* KEY_F23: the F23 key.
* KEY_F24: the F24 key.

## Arrow keys
* KEY_RIGHT: the Right Arrow key.
* KEY_LEFT: the Left Arrow key.
* KEY_DOWN: the Down Arrow key.
* KEY_UP: the Up Arrow key.

## Numpad keys
* KEY_NUMLOCKCLEAR: the Num Lock key.
* KEY_NUMPAD_DIVIDE: the numpad divide key.
* KEY_NUMPAD_MULTIPLY: the numpad multiply key.
* KEY_NUMPAD_MINUS: the numpad minus key.
* KEY_NUMPAD_PLUS: the numpad plus key.
* KEY_NUMPAD_ENTER: the numpad enter key.
* KEY_NUMPAD_1: the Numpad 1 key.
* KEY_NUMPAD_2: the Numpad 2 key.
* KEY_NUMPAD_3: the Numpad 3 key.
* KEY_NUMPAD_4: the Numpad 4 key.
* KEY_NUMPAD_5: the Numpad 5 key.
* KEY_NUMPAD_6: the Numpad 6 key.
* KEY_NUMPAD_7: the Numpad 7 key.
* KEY_NUMPAD_8: the Numpad 8 key.
* KEY_NUMPAD_9: the Numpad 9 key.
* KEY_NUMPAD_0: the Numpad 0 key.
* KEY_NUMPAD_PERIOD: the Numpad Period key.
* KEY_NUMPAD_EQUALS: the Numpad Equals key, found on many Mac keyboards.
* KEY_NUMPAD_COMMA: the Numpad Comma key, found on some keyboards such as Brazilian ones.

These codes don't depend on whether num lock is on.

## Modifier keys
* KEY_LCTRL: the Left Control key.
* KEY_LSHIFT: the Left Shift key.
* KEY_LALT: the Left Alt key.
* KEY_LGUI: the left windows/command/super key (depending on platform).
* KEY_RCTRL: the Right Control key.
* KEY_RSHIFT: the Right Shift key.
* KEY_RALT: the Right Alt key.
* KEY_RGUI: the right windows/command/super key (depending on platform).

## Miscellaneous keys
* KEY_MODE: the Mode key.
* KEY_APPLICATION: the Application key.
* KEY_POWER: the Power key.
* KEY_PRINTSCREEN: the Print Screen key.
* KEY_SCROLLLOCK: the Scroll Lock key.
* KEY_PAUSE: the Pause key.
* KEY_INSERT: the Insert key.
* KEY_HOME: the Home key.
* KEY_PAGEUP: the Page Up key.
* KEY_DELETE: the Delete key.
* KEY_END: the End key.
* KEY_PAGEDOWN: the Page Down key.

## Media keys
* KEY_MUTE: the Mute key.
* KEY_VOLUMEUP: the Volume Up key.
* KEY_VOLUMEDOWN: the Volume Down key.
* KEY_MEDIA_NEXT_TRACK: the next track key.
* KEY_MEDIA_PREVIOUS_TRACK: the previous track key.
* KEY_MEDIA_STOP: the stop media key.
* KEY_MEDIA_PLAY: the play media key.
* KEY_MEDIA_SELECT: the media select key.

## Browser and Application keys
* KEY_AC_SEARCH: the AC Search key.
* KEY_AC_HOME: the AC Home key.
* KEY_AC_BACK: the AC Back key.
* KEY_AC_FORWARD: the AC Forward key.
* KEY_AC_STOP: the AC Stop key.
* KEY_AC_REFRESH: the AC Refresh key.
* KEY_AC_BOOKMARKS: the AC Bookmarks key.

## Additional keys
* KEY_MEDIA_EJECT: the eject key.
* KEY_SLEEP: the sleep key.
* KEY_MEDIA_REWIND: the media rewind key.
* KEY_MEDIA_FAST_FORWARD: the media fast forward key.
* KEY_SOFTLEFT: the Soft Left key.
* KEY_SOFTRIGHT: the Soft Right key.
* KEY_CALL: the Call key.
* KEY_ENDCALL: the End Call key.
* KEY_EXECUTE: the Execute key.
* KEY_HELP: the Help key.
* KEY_MENU: the Menu key. The key that opens the context menu on most PC keyboards is KEY_APPLICATION instead.
* KEY_SELECT: the Select key.
* KEY_STOP: the Stop key.
* KEY_AGAIN: the Again (redo) key.
* KEY_UNDO: the Undo key.
* KEY_CUT: the Cut key.
* KEY_COPY: the Copy key.
* KEY_PASTE: the Paste key.
* KEY_FIND: the Find key.

## Keys of international keyboards
* KEY_INTERNATIONAL1 to KEY_INTERNATIONAL9: extra keys, used mainly by Japanese and some other Asian keyboards.
* KEY_LANG1 to KEY_LANG9: keys that switch the input language, used mainly by Korean and Japanese keyboards.

## Rare keys
These codes exist because the USB standard defines them, but hardly any keyboard has such keys. Don't use them as default keys in a game.
* KEY_ALTERASE: the Alternate Erase key.
* KEY_SYSREQ: the System Request key.
* KEY_CANCEL: the Cancel key.
* KEY_CLEAR: the Clear key.
* KEY_SDL_PRIOR: the Prior key. This is not the Page Up key, which is KEY_PAGEUP.
* KEY_RETURN2: a second Return key.
* KEY_SEPARATOR: the Separator key.
* KEY_OUT: the Out key.
* KEY_OPER: the Oper key.
* KEY_CLEARAGAIN: the Clear/Again key.
* KEY_CRSEL: the CrSel key.
* KEY_EXSEL: the ExSel key.
* KEY_THOUSANDSSEPARATOR: the thousands separator key.
* KEY_DECIMALSEPARATOR: the decimal separator key.
* KEY_CURRENCYUNIT: the currency unit key.
* KEY_CURRENCYSUBUNIT: the currency subunit key.

The following keys are only found on special keypads:
* KEY_NUMPAD_EQUALSAS400: the equals key of AS/400 keyboards.
* KEY_NUMPAD_00 and KEY_NUMPAD_000: keys that type several zeros.
* KEY_NUMPAD_A, KEY_NUMPAD_B, KEY_NUMPAD_C, KEY_NUMPAD_D, KEY_NUMPAD_E and KEY_NUMPAD_F: hexadecimal digits.
* KEY_NUMPAD_LEFTPAREN, KEY_NUMPAD_RIGHTPAREN, KEY_NUMPAD_LEFTBRACE and KEY_NUMPAD_RIGHTBRACE: parentheses and braces.
* KEY_NUMPAD_TAB, KEY_NUMPAD_BACKSPACE and KEY_NUMPAD_SPACE: tab, backspace and space.
* KEY_NUMPAD_XOR, KEY_NUMPAD_POWER, KEY_NUMPAD_PERCENT, KEY_NUMPAD_LESS, KEY_NUMPAD_GREATER, KEY_NUMPAD_AMPERSAND, KEY_NUMPAD_DBLAMPERSAND, KEY_NUMPAD_VERTICALBAR, KEY_NUMPAD_DBLVERTICALBAR, KEY_NUMPAD_COLON, KEY_NUMPAD_HASH, KEY_NUMPAD_AT and KEY_NUMPAD_EXCLAM: operators and symbols.
* KEY_NUMPAD_MEMSTORE, KEY_NUMPAD_MEMRECALL, KEY_NUMPAD_MEMCLEAR, KEY_NUMPAD_MEMADD, KEY_NUMPAD_MEMSUBTRACT, KEY_NUMPAD_MEMMULTIPLY and KEY_NUMPAD_MEMDIVIDE: the memory keys of a calculator.
* KEY_NUMPAD_PLUSMINUS, KEY_NUMPAD_CLEAR and KEY_NUMPAD_CLEARENTRY: change the sign, clear, and clear the last entry.
* KEY_NUMPAD_BINARY, KEY_NUMPAD_OCTAL, KEY_NUMPAD_DECIMAL and KEY_NUMPAD_HEXADECIMAL: choose the number system.

## Example:
```NVGT
// Moves a player with the arrows or with W, A, S and D.
void main() {
	int x = 0, y = 0;
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Move with the arrows or with W, A, S and D. Press escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		int old_x = x, old_y = y;
		if (key_pressed(KEY_LEFT) || key_pressed(KEY_A)) x--;
		if (key_pressed(KEY_RIGHT) || key_pressed(KEY_D)) x++;
		if (key_pressed(KEY_UP) || key_pressed(KEY_W)) y++;
		if (key_pressed(KEY_DOWN) || key_pressed(KEY_S)) y--;
		if (x != old_x || y != old_y) screen_reader_output(x + ", " + y, true);
	}
}
```
