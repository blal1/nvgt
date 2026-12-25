# Key Codes and Constants

This appendix lists every constant used for keyboard, mouse, joystick and touch input. The number in parentheses after each name is its value, which is what you see if you print a key code or store one in a settings file.

## Keyboard Key Codes (key_code enum)

The `key_code` enumeration is used with `key_pressed()`, `key_repeating()`, `key_released()`, `key_down()`, `key_up()`, `simulate_key_down()`, `simulate_key_up()`, `insure_key_up()` and `get_key_name()`, and is what the arrays returned by `keys_pressed()`, `keys_down()` and `keys_released()` contain.

A key code names a physical position on the keyboard, not the character printed on it. The names follow the US layout: `KEY_Q` is always the first letter key of the top row, which types an A on a French AZERTY keyboard. This is what you want for movement and action keys, because the shape of the keys under the hand stays the same everywhere. To find out what the user typed, for example in an input field, use `get_characters()` instead, which takes the layout into account.

To print the name of a key, for example in a menu that lets the player redefine the controls, use `get_key_name()`. It returns English names such as "Left GUI" or "Keypad 1". `get_key_code()` does the reverse and returns 0 (`KEY_UNKNOWN`) if the name isn't known.

### Letter Keys

* KEY_A (4): letter A.
* KEY_B (5): letter B.
* KEY_C (6): letter C.
* KEY_D (7): letter D.
* KEY_E (8): letter E.
* KEY_F (9): letter F.
* KEY_G (10): letter G.
* KEY_H (11): letter H.
* KEY_I (12): letter I.
* KEY_J (13): letter J.
* KEY_K (14): letter K.
* KEY_L (15): letter L.
* KEY_M (16): letter M.
* KEY_N (17): letter N.
* KEY_O (18): letter O.
* KEY_P (19): letter P.
* KEY_Q (20): letter Q.
* KEY_R (21): letter R.
* KEY_S (22): letter S.
* KEY_T (23): letter T.
* KEY_U (24): letter U.
* KEY_V (25): letter V.
* KEY_W (26): letter W.
* KEY_X (27): letter X.
* KEY_Y (28): letter Y.
* KEY_Z (29): letter Z.

### Number Keys

* KEY_1 (30): number 1 in the row above the letters.
* KEY_2 (31): number 2 in the row above the letters.
* KEY_3 (32): number 3 in the row above the letters.
* KEY_4 (33): number 4 in the row above the letters.
* KEY_5 (34): number 5 in the row above the letters.
* KEY_6 (35): number 6 in the row above the letters.
* KEY_7 (36): number 7 in the row above the letters.
* KEY_8 (37): number 8 in the row above the letters.
* KEY_9 (38): number 9 in the row above the letters.
* KEY_0 (39): number 0 in the row above the letters.

### Function Keys

* KEY_F1 (58): F1.
* KEY_F2 (59): F2.
* KEY_F3 (60): F3.
* KEY_F4 (61): F4.
* KEY_F5 (62): F5.
* KEY_F6 (63): F6.
* KEY_F7 (64): F7.
* KEY_F8 (65): F8.
* KEY_F9 (66): F9.
* KEY_F10 (67): F10.
* KEY_F11 (68): F11.
* KEY_F12 (69): F12.
* KEY_F13 (104): F13.
* KEY_F14 (105): F14.
* KEY_F15 (106): F15.
* KEY_F16 (107): F16.
* KEY_F17 (108): F17.
* KEY_F18 (109): F18.
* KEY_F19 (110): F19.
* KEY_F20 (111): F20.
* KEY_F21 (112): F21.
* KEY_F22 (113): F22.
* KEY_F23 (114): F23.
* KEY_F24 (115): F24.

### Navigation Keys

* KEY_UP (82): up arrow.
* KEY_DOWN (81): down arrow.
* KEY_LEFT (80): left arrow.
* KEY_RIGHT (79): right arrow.
* KEY_HOME (74): home.
* KEY_END (77): end.
* KEY_PAGEUP (75): page up.
* KEY_PAGEDOWN (78): page down.
* KEY_INSERT (73): insert.
* KEY_DELETE (76): delete.

### Modifier and Lock Keys

* KEY_LSHIFT (225): left shift.
* KEY_RSHIFT (229): right shift.
* KEY_LCTRL (224): left control.
* KEY_RCTRL (228): right control.
* KEY_LALT (226): left alt, or left option on a Mac.
* KEY_RALT (230): right alt (alt gr on many layouts), or right option on a Mac.
* KEY_LGUI (227): left Windows key, or left command on a Mac.
* KEY_RGUI (231): right Windows key, or right command on a Mac.
* KEY_CAPSLOCK (57): caps lock.
* KEY_SCROLLLOCK (71): scroll lock.
* KEY_NUMLOCKCLEAR (83): num lock, or clear on a Mac keyboard.
* KEY_MODE (257): mode switch.

### Editing Keys

* KEY_RETURN (40): enter on the main part of the keyboard.
* KEY_RETURN2 (158): a second return key found on a few keyboards; it is neither KEY_RETURN nor the numpad enter.
* KEY_ESCAPE (41): escape.
* KEY_BACK (42): backspace.
* KEY_TAB (43): tab.
* KEY_SPACE (44): space bar.

### Punctuation and Symbols

The names are those of the US layout.

* KEY_MINUS (45): minus.
* KEY_EQUALS (46): equals.
* KEY_LEFTBRACKET (47): left square bracket.
* KEY_RIGHTBRACKET (48): right square bracket.
* KEY_BACKSLASH (49): backslash.
* KEY_NONUSHASH (50): the extra key next to enter on ISO keyboards; most of them report KEY_BACKSLASH instead.
* KEY_SEMICOLON (51): semicolon.
* KEY_APOSTROPHE (52): apostrophe.
* KEY_GRAVE (53): grave accent, the key above tab.
* KEY_COMMA (54): comma.
* KEY_PERIOD (55): period.
* KEY_SLASH (56): slash.
* KEY_NONUSBACKSLASH (100): the extra key between left shift and the first letter of the bottom row on ISO keyboards.

### Numpad Keys

These are separate from the digits above the letters and from the main enter key. Their codes do not change with num lock.

* KEY_NUMPAD_0 (98): numpad 0.
* KEY_NUMPAD_1 (89): numpad 1.
* KEY_NUMPAD_2 (90): numpad 2.
* KEY_NUMPAD_3 (91): numpad 3.
* KEY_NUMPAD_4 (92): numpad 4.
* KEY_NUMPAD_5 (93): numpad 5.
* KEY_NUMPAD_6 (94): numpad 6.
* KEY_NUMPAD_7 (95): numpad 7.
* KEY_NUMPAD_8 (96): numpad 8.
* KEY_NUMPAD_9 (97): numpad 9.
* KEY_NUMPAD_DIVIDE (84): numpad divide.
* KEY_NUMPAD_MULTIPLY (85): numpad multiply.
* KEY_NUMPAD_MINUS (86): numpad minus.
* KEY_NUMPAD_PLUS (87): numpad plus.
* KEY_NUMPAD_ENTER (88): numpad enter.
* KEY_NUMPAD_PERIOD (99): numpad period, which is also delete when num lock is off.
* KEY_NUMPAD_EQUALS (103): numpad equals.
* KEY_NUMPAD_COMMA (133): numpad comma.
* KEY_NUMPAD_00 (176): numpad double zero.
* KEY_NUMPAD_000 (177): numpad triple zero.

### Rare Numpad Keys

These exist on calculators and special keyboards. `KEY_NUMPAD_DECIMAL` is the key that selects decimal numbers, not the decimal point, which is `KEY_NUMPAD_PERIOD`.

* KEY_NUMPAD_EQUALSAS400 (134): numpad equals on AS/400 keyboards.
* KEY_NUMPAD_LEFTPAREN (182): numpad left parenthesis.
* KEY_NUMPAD_RIGHTPAREN (183): numpad right parenthesis.
* KEY_NUMPAD_LEFTBRACE (184): numpad left brace.
* KEY_NUMPAD_RIGHTBRACE (185): numpad right brace.
* KEY_NUMPAD_TAB (186): numpad tab.
* KEY_NUMPAD_BACKSPACE (187): numpad backspace.
* KEY_NUMPAD_A (188): numpad hexadecimal digit A.
* KEY_NUMPAD_B (189): numpad hexadecimal digit B.
* KEY_NUMPAD_C (190): numpad hexadecimal digit C.
* KEY_NUMPAD_D (191): numpad hexadecimal digit D.
* KEY_NUMPAD_E (192): numpad hexadecimal digit E.
* KEY_NUMPAD_F (193): numpad hexadecimal digit F.
* KEY_NUMPAD_XOR (194): numpad exclusive or.
* KEY_NUMPAD_POWER (195): numpad power.
* KEY_NUMPAD_PERCENT (196): numpad percent.
* KEY_NUMPAD_LESS (197): numpad less than.
* KEY_NUMPAD_GREATER (198): numpad greater than.
* KEY_NUMPAD_AMPERSAND (199): numpad ampersand.
* KEY_NUMPAD_DBLAMPERSAND (200): numpad double ampersand.
* KEY_NUMPAD_VERTICALBAR (201): numpad vertical bar.
* KEY_NUMPAD_DBLVERTICALBAR (202): numpad double vertical bar.
* KEY_NUMPAD_COLON (203): numpad colon.
* KEY_NUMPAD_HASH (204): numpad hash.
* KEY_NUMPAD_SPACE (205): numpad space.
* KEY_NUMPAD_AT (206): numpad at sign.
* KEY_NUMPAD_EXCLAM (207): numpad exclamation mark.
* KEY_NUMPAD_MEMSTORE (208): numpad memory store.
* KEY_NUMPAD_MEMRECALL (209): numpad memory recall.
* KEY_NUMPAD_MEMCLEAR (210): numpad memory clear.
* KEY_NUMPAD_MEMADD (211): numpad memory add.
* KEY_NUMPAD_MEMSUBTRACT (212): numpad memory subtract.
* KEY_NUMPAD_MEMMULTIPLY (213): numpad memory multiply.
* KEY_NUMPAD_MEMDIVIDE (214): numpad memory divide.
* KEY_NUMPAD_PLUSMINUS (215): numpad plus or minus.
* KEY_NUMPAD_CLEAR (216): numpad clear.
* KEY_NUMPAD_CLEARENTRY (217): numpad clear entry.
* KEY_NUMPAD_BINARY (218): numpad binary.
* KEY_NUMPAD_OCTAL (219): numpad octal.
* KEY_NUMPAD_DECIMAL (220): numpad decimal.
* KEY_NUMPAD_HEXADECIMAL (221): numpad hexadecimal.

### System Keys

* KEY_PRINTSCREEN (70): print screen.
* KEY_PAUSE (72): pause.
* KEY_APPLICATION (101): the context menu key found near right control on Windows keyboards.
* KEY_MENU (118): menu, a key of some Unix keyboards; for the context menu key use KEY_APPLICATION.
* KEY_POWER (102): power.
* KEY_SLEEP (258): sleep.
* KEY_MUTE (127): mute.
* KEY_VOLUMEUP (128): volume up.
* KEY_VOLUMEDOWN (129): volume down.
* KEY_HELP (117): help.
* KEY_EXECUTE (116): execute.
* KEY_SELECT (119): select.
* KEY_STOP (120): stop.
* KEY_AGAIN (121): again, or redo.
* KEY_UNDO (122): undo.
* KEY_CUT (123): cut.
* KEY_COPY (124): copy.
* KEY_PASTE (125): paste.
* KEY_FIND (126): find.
* KEY_ALTERASE (153): alternate erase.
* KEY_SYSREQ (154): system request.
* KEY_CANCEL (155): cancel.
* KEY_CLEAR (156): clear.
* KEY_CLEARAGAIN (162): clear or again.
* KEY_SDL_PRIOR (157): prior. This is a key of its own and not page up, which is KEY_PAGEUP.
* KEY_SEPARATOR (159): separator.
* KEY_OUT (160): out.
* KEY_OPER (161): oper.
* KEY_CRSEL (163): cursor select.
* KEY_EXSEL (164): extend selection.
* KEY_THOUSANDSSEPARATOR (178): thousands separator.
* KEY_DECIMALSEPARATOR (179): decimal separator.
* KEY_CURRENCYUNIT (180): currency unit.
* KEY_CURRENCYSUBUNIT (181): currency subunit.

### Media Keys

The operating system or a media player may take these before your game sees them.

* KEY_MEDIA_PLAY (262): play.
* KEY_MEDIA_STOP (269): stop.
* KEY_MEDIA_NEXT_TRACK (267): next track.
* KEY_MEDIA_PREVIOUS_TRACK (268): previous track.
* KEY_MEDIA_REWIND (266): rewind.
* KEY_MEDIA_FAST_FORWARD (265): fast forward.
* KEY_MEDIA_EJECT (270): eject.
* KEY_MEDIA_SELECT (272): media select.

### Browser and Application Control Keys

On Android, the back button or gesture is reported as `KEY_AC_BACK`.

* KEY_AC_SEARCH (280): search.
* KEY_AC_HOME (281): home.
* KEY_AC_BACK (282): back.
* KEY_AC_FORWARD (283): forward.
* KEY_AC_STOP (284): stop.
* KEY_AC_REFRESH (285): refresh.
* KEY_AC_BOOKMARKS (286): bookmarks.

### International Keys

These are the additional keys of Asian and Brazilian keyboards.

* KEY_INTERNATIONAL1 (135): international key 1.
* KEY_INTERNATIONAL2 (136): international key 2.
* KEY_INTERNATIONAL3 (137): international key 3.
* KEY_INTERNATIONAL4 (138): international key 4.
* KEY_INTERNATIONAL5 (139): international key 5.
* KEY_INTERNATIONAL6 (140): international key 6.
* KEY_INTERNATIONAL7 (141): international key 7.
* KEY_INTERNATIONAL8 (142): international key 8.
* KEY_INTERNATIONAL9 (143): international key 9.
* KEY_LANG1 (144): language key 1.
* KEY_LANG2 (145): language key 2.
* KEY_LANG3 (146): language key 3.
* KEY_LANG4 (147): language key 4.
* KEY_LANG5 (148): language key 5.
* KEY_LANG6 (149): language key 6.
* KEY_LANG7 (150): language key 7.
* KEY_LANG8 (151): language key 8.
* KEY_LANG9 (152): language key 9.

### Phone Keys

* KEY_SOFTLEFT (287): left multifunction button below the screen.
* KEY_SOFTRIGHT (288): right multifunction button below the screen.
* KEY_CALL (289): accept a call.
* KEY_ENDCALL (290): reject or end a call.

### Unknown Key

* KEY_UNKNOWN (0): not a key. This is also what get_key_code returns for a name it does not know.

## Key Modifiers (key_modifier enum)

The global property `keyboard_modifiers` holds the modifier keys that are down and the locks that are on, as a combination of these flags. Test it with the bitwise and operator:

```NVGT
void main() {
	show_window("Modifier test");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (key_pressed(KEY_S)) {
			if (keyboard_modifiers & KEYMOD_CTRL != 0) screen_reader_speak("Save", true);
			else screen_reader_speak("S", true);
		}
	}
}
```

* KEYMOD_NONE (0): no modifier.
* KEYMOD_LSHIFT (1): left shift.
* KEYMOD_RSHIFT (2): right shift.
* KEYMOD_LCTRL (64): left control.
* KEYMOD_RCTRL (128): right control.
* KEYMOD_LALT (256): left alt.
* KEYMOD_RALT (512): right alt.
* KEYMOD_LGUI (1024): left Windows or command key.
* KEYMOD_RGUI (2048): right Windows or command key.
* KEYMOD_NUM (4096): num lock is on.
* KEYMOD_CAPS (8192): caps lock is on.
* KEYMOD_MODE (16384): alt gr.
* KEYMOD_SCROLL (32768): scroll lock is on.
* KEYMOD_SHIFT (3): either shift key.
* KEYMOD_CTRL (192): either control key.
* KEYMOD_ALT (768): either alt key.
* KEYMOD_GUI (3072): either Windows or command key.

## Mouse Buttons

The mouse functions (`mouse_pressed()`, `mouse_down()`, `mouse_released()`, `mouse_up()`) take a plain number. There are no named constants for these.

* 1: left button.
* 2: middle button, or pressing the wheel.
* 3: right button.
* 4: first side button, usually back.
* 5: second side button, usually forward.

In BGT the buttons were numbered from 0, with 0 for left, 1 for right and 2 for middle, so scripts that use the mouse must be adapted.

## Joystick Constants

### Joystick Buttons (joystick_control_type enum)

Face buttons are named after an Xbox controller but identify a position, so `JOYSTICK_BUTTON_A` is the bottom button on every controller. On Nintendo controllers the letters printed on A and B, and on X and Y, are the other way around.

* JOYSTICK_BUTTON_INVALID (-1): not a button.
* JOYSTICK_BUTTON_A (0): bottom face button: A on Xbox, cross on PlayStation.
* JOYSTICK_BUTTON_B (1): right face button: B on Xbox, circle on PlayStation.
* JOYSTICK_BUTTON_X (2): left face button: X on Xbox, square on PlayStation.
* JOYSTICK_BUTTON_Y (3): top face button: Y on Xbox, triangle on PlayStation.
* JOYSTICK_BUTTON_BACK (4): back, view, share or select.
* JOYSTICK_BUTTON_GUIDE (5): the button with the maker's logo, or home.
* JOYSTICK_BUTTON_START (6): start, menu or options.
* JOYSTICK_CONTROL_LEFT_STICK (7): pressing the left stick.
* JOYSTICK_CONTROL_RIGHT_STICK (8): pressing the right stick.
* JOYSTICK_CONTROL_LEFT_SHOULDER (9): left shoulder button: LB or L1.
* JOYSTICK_CONTROL_RIGHT_SHOULDER (10): right shoulder button: RB or R1.
* JOYSTICK_CONTROL_DPAD_UP (11): directional pad up.
* JOYSTICK_CONTROL_DPAD_DOWN (12): directional pad down.
* JOYSTICK_CONTROL_DPAD_LEFT (13): directional pad left.
* JOYSTICK_CONTROL_DPAD_RIGHT (14): directional pad right.
* JOYSTICK_BUTTON_MISC (15): an additional button, such as share on Xbox Series, the microphone button of the PS5 or capture on the Switch.
* JOYSTICK_CONTROL_PADDLE1 (16): upper paddle under the right hand.
* JOYSTICK_CONTROL_PADDLE2 (17): upper paddle under the left hand.
* JOYSTICK_CONTROL_PADDLE3 (18): lower paddle under the right hand.
* JOYSTICK_CONTROL_PADDLE4 (19): lower paddle under the left hand.
* JOYSTICK_CONTROL_TOUCHPAD (20): pressing the touchpad.

### Joystick Types (joystick_type enum)

* JOYSTICK_TYPE_UNKNOWN (0): unknown.
* JOYSTICK_TYPE_STANDARD (1): a gamepad of no particular known kind.
* JOYSTICK_TYPE_XBOX360 (2): Xbox 360 controller.
* JOYSTICK_TYPE_XBOX1 (3): Xbox One controller.
* JOYSTICK_TYPE_PS3 (4): PlayStation 3 controller.
* JOYSTICK_TYPE_PS4 (5): PlayStation 4 controller.
* JOYSTICK_TYPE_PS5 (6): PlayStation 5 controller.
* JOYSTICK_TYPE_NINTENDO_SWITCH_PRO (7): Nintendo Switch Pro controller.
* JOYSTICK_TYPE_NINTENDO_SWITCH_JOYCON_LEFT (8): left Joy-Con.
* JOYSTICK_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT (9): right Joy-Con.
* JOYSTICK_TYPE_NINTENDO_SWITCH_JOYCON_PAIR (10): both Joy-Cons used as one controller.

### Joystick Bind Types (joystick_bind_type enum)

* JOYSTICK_BIND_TYPE_NONE (0): not bound.
* JOYSTICK_BIND_TYPE_BUTTON (1): bound to a button.
* JOYSTICK_BIND_TYPE_AXIS (2): bound to an axis.
* JOYSTICK_BIND_TYPE_HAT (3): bound to a hat.

### Joystick Power States (joystick_power_state enum)

* JOYSTICK_POWER_ERROR (-1): the state could not be determined because of an error.
* JOYSTICK_POWER_UNKNOWN (0): the state is not known.
* JOYSTICK_POWER_ON_BATTERY (1): running on its battery.
* JOYSTICK_POWER_NO_BATTERY (2): plugged in, without a battery.
* JOYSTICK_POWER_CHARGING (3): plugged in and charging.
* JOYSTICK_POWER_CHARGED (4): plugged in and fully charged.

## Motion Sensor Types (motion_sensor_type enum)

* MOTION_SENSOR_INVALID (-1): no sensor.
* MOTION_SENSOR_UNKNOWN (0): a sensor of another kind.
* MOTION_SENSOR_ACCELEROMETER (1): acceleration including gravity, in meters per second squared.
* MOTION_SENSOR_GYROSCOPE (2): speed of rotation, in radians per second.
* MOTION_SENSOR_ACCELEROMETER_LEFT (3): accelerometer of a left Joy-Con or of a Wii nunchuk.
* MOTION_SENSOR_GYROSCOPE_LEFT (4): gyroscope of a left Joy-Con.
* MOTION_SENSOR_ACCELEROMETER_RIGHT (5): accelerometer of a right Joy-Con.
* MOTION_SENSOR_GYROSCOPE_RIGHT (6): gyroscope of a right Joy-Con.

## Touch Constants

### Touch Device Types (touch_device_type enum)

* TOUCH_DEVICE_TYPE_INVALID (-1): not a valid touch device.
* TOUCH_DEVICE_DIRECT (0): a touch screen; positions are relative to the window.
* TOUCH_DEVICE_INDIRECT_ABSOLUTE (1): a trackpad that reports absolute positions.
* TOUCH_DEVICE_INDIRECT_RELATIVE (2): a trackpad that reports positions relative to the cursor.

## BGT to NVGT Key Constant Migration

These BGT names have a different name in NVGT. Include `bgt_compat.nvgt` to keep using the old ones; everything in this list except `KEY_DASH`, which is only a convenience, was a constant in BGT.

* KEY_PRIOR is now KEY_PAGEUP.
* KEY_NEXT is now KEY_PAGEDOWN.
* KEY_LCONTROL is now KEY_LCTRL.
* KEY_RCONTROL is now KEY_RCTRL.
* KEY_LWIN is now KEY_LGUI.
* KEY_RWIN is now KEY_RGUI.
* KEY_LMENU is now KEY_LALT.
* KEY_RMENU is now KEY_RALT.
* KEY_LBRACKET is now KEY_LEFTBRACKET.
* KEY_RBRACKET is now KEY_RIGHTBRACKET.
* KEY_NUMPADENTER is now KEY_NUMPAD_ENTER.
* KEY_DASH is now KEY_MINUS.
* KEY_CAPITAL is now KEY_CAPSLOCK.
* KEY_SCROLL is now KEY_SCROLLLOCK.
* KEY_NUMLOCK is now KEY_NUMLOCKCLEAR.
* KEY_NUMPAD0 is now KEY_NUMPAD_0.
* KEY_NUMPAD1 is now KEY_NUMPAD_1.
* KEY_NUMPAD2 is now KEY_NUMPAD_2.
* KEY_NUMPAD3 is now KEY_NUMPAD_3.
* KEY_NUMPAD4 is now KEY_NUMPAD_4.
* KEY_NUMPAD5 is now KEY_NUMPAD_5.
* KEY_NUMPAD6 is now KEY_NUMPAD_6.
* KEY_NUMPAD7 is now KEY_NUMPAD_7.
* KEY_NUMPAD8 is now KEY_NUMPAD_8.
* KEY_NUMPAD9 is now KEY_NUMPAD_9.
* KEY_DECIMAL is now KEY_NUMPAD_PERIOD.
* KEY_ADD is now KEY_NUMPAD_PLUS.
* KEY_SUBTRACT is now KEY_NUMPAD_MINUS.
* KEY_MULTIPLY is now KEY_NUMPAD_MULTIPLY.
* KEY_DIVIDE is now KEY_NUMPAD_DIVIDE.
* KEY_NUMPADCOMMA is now KEY_NUMPAD_COMMA.
* KEY_NUMPADEQUALS is now KEY_NUMPAD_EQUALS.
* KEY_APPS is now KEY_APPLICATION.
* KEY_SYSRQ is now KEY_SYSREQ.
* KEY_PLAYPAUSE is now KEY_MEDIA_PLAY.
* KEY_MEDIASTOP is now KEY_MEDIA_STOP.
* KEY_PREVTRACK is now KEY_MEDIA_PREVIOUS_TRACK.
* KEY_NEXTTRACK is now KEY_MEDIA_NEXT_TRACK.
* KEY_WEBHOME is now KEY_AC_HOME.
* KEY_WEBSEARCH is now KEY_AC_SEARCH.
* KEY_WEBFAVORITES is now KEY_AC_BOOKMARKS.
* KEY_WEBREFRESH is now KEY_AC_REFRESH.
* KEY_WEBSTOP is now KEY_AC_STOP.
* KEY_WEBFORWARD is now KEY_AC_FORWARD.
* KEY_WEBBACK is now KEY_AC_BACK.
* KEY_MEDIASELECT is now KEY_MEDIA_SELECT.

The following BGT constants have no direct equivalent and are not defined by `bgt_compat.nvgt`:

* KEY_OEM_102: use KEY_NONUSBACKSLASH.
* KEY_KANA, KEY_KANJI, KEY_CONVERT, KEY_NOCONVERT, KEY_YEN, KEY_ABNT_C1 and KEY_ABNT_C2: these keys are reported as one of the international or language keys.
* KEY_WAKE, KEY_CALCULATOR, KEY_MAIL, KEY_MYCOMPUTER, KEY_AT, KEY_AX, KEY_CIRCUMFLEX, KEY_COLON, KEY_UNDERLINE and KEY_UNLABELED.

The values are not the same either: NVGT uses the codes of the USB standard. A key binding that a BGT game saved as a number must therefore be reset, or converted with a table of your own.

## Example

This program says the name of every key that is pressed, which is a simple way of discovering what a keyboard sends.

```NVGT
void main() {
	show_window("Key names");
	screen_reader_speak("Press keys to hear their names. Escape exits.", true);
	while (true) {
		wait(5);
		int[]@ pressed = keys_pressed();
		for (uint i = 0; i < pressed.length(); i++) {
			if (pressed[i] == KEY_ESCAPE) return;
			string name = get_key_name(pressed[i]);
			if (name.empty()) name = "unnamed key";
			screen_reader_speak(name + ", code " + pressed[i], true);
		}
	}
}
```
