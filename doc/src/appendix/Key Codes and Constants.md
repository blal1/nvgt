# Key Codes and Constants

This appendix provides a complete reference of all keyboard, joystick, and modifier key constants available in NVGT.

## Keyboard Key Codes (key_code enum)

NVGT uses SDL3 scancodes for keyboard input, exposed through the `key_code` enumeration. Use these constants with functions like `key_pressed()`, `key_down()`, and `key_released()`.

### Letter Keys

| Constant | Description |
|----------|-------------|
| KEY_A | Letter A |
| KEY_B | Letter B |
| KEY_C | Letter C |
| KEY_D | Letter D |
| KEY_E | Letter E |
| KEY_F | Letter F |
| KEY_G | Letter G |
| KEY_H | Letter H |
| KEY_I | Letter I |
| KEY_J | Letter J |
| KEY_K | Letter K |
| KEY_L | Letter L |
| KEY_M | Letter M |
| KEY_N | Letter N |
| KEY_O | Letter O |
| KEY_P | Letter P |
| KEY_Q | Letter Q |
| KEY_R | Letter R |
| KEY_S | Letter S |
| KEY_T | Letter T |
| KEY_U | Letter U |
| KEY_V | Letter V |
| KEY_W | Letter W |
| KEY_X | Letter X |
| KEY_Y | Letter Y |
| KEY_Z | Letter Z |

### Number Keys

| Constant | Description |
|----------|-------------|
| KEY_0 | Number 0 |
| KEY_1 | Number 1 |
| KEY_2 | Number 2 |
| KEY_3 | Number 3 |
| KEY_4 | Number 4 |
| KEY_5 | Number 5 |
| KEY_6 | Number 6 |
| KEY_7 | Number 7 |
| KEY_8 | Number 8 |
| KEY_9 | Number 9 |

### Function Keys

| Constant | Description |
|----------|-------------|
| KEY_F1 | Function key F1 |
| KEY_F2 | Function key F2 |
| KEY_F3 | Function key F3 |
| KEY_F4 | Function key F4 |
| KEY_F5 | Function key F5 |
| KEY_F6 | Function key F6 |
| KEY_F7 | Function key F7 |
| KEY_F8 | Function key F8 |
| KEY_F9 | Function key F9 |
| KEY_F10 | Function key F10 |
| KEY_F11 | Function key F11 |
| KEY_F12 | Function key F12 |
| KEY_F13 | Function key F13 |
| KEY_F14 | Function key F14 |
| KEY_F15 | Function key F15 |
| KEY_F16 | Function key F16 |
| KEY_F17 | Function key F17 |
| KEY_F18 | Function key F18 |
| KEY_F19 | Function key F19 |
| KEY_F20 | Function key F20 |
| KEY_F21 | Function key F21 |
| KEY_F22 | Function key F22 |
| KEY_F23 | Function key F23 |
| KEY_F24 | Function key F24 |

### Navigation Keys

| Constant | Description |
|----------|-------------|
| KEY_UP | Arrow up |
| KEY_DOWN | Arrow down |
| KEY_LEFT | Arrow left |
| KEY_RIGHT | Arrow right |
| KEY_HOME | Home |
| KEY_END | End |
| KEY_PAGEUP | Page up |
| KEY_PAGEDOWN | Page down |
| KEY_INSERT | Insert |
| KEY_DELETE | Delete |

### Modifier Keys

| Constant | Description |
|----------|-------------|
| KEY_LSHIFT | Left shift |
| KEY_RSHIFT | Right shift |
| KEY_LCTRL | Left control |
| KEY_RCTRL | Right control |
| KEY_LALT | Left alt |
| KEY_RALT | Right alt |
| KEY_LGUI | Left GUI (Windows/Command key) |
| KEY_RGUI | Right GUI (Windows/Command key) |
| KEY_CAPSLOCK | Caps lock |
| KEY_SCROLLLOCK | Scroll lock |
| KEY_NUMLOCKCLEAR | Num lock |
| KEY_MODE | Mode key |

### Editing Keys

| Constant | Description |
|----------|-------------|
| KEY_RETURN | Enter/Return |
| KEY_RETURN2 | Secondary return (some keyboards) |
| KEY_ESCAPE | Escape |
| KEY_BACK | Backspace |
| KEY_TAB | Tab |
| KEY_SPACE | Spacebar |

### Punctuation and Symbols

| Constant | Description |
|----------|-------------|
| KEY_MINUS | Minus/hyphen |
| KEY_EQUALS | Equals sign |
| KEY_LEFTBRACKET | Left bracket [ |
| KEY_RIGHTBRACKET | Right bracket ] |
| KEY_BACKSLASH | Backslash \ |
| KEY_NONUSHASH | Non-US hash |
| KEY_SEMICOLON | Semicolon ; |
| KEY_APOSTROPHE | Apostrophe ' |
| KEY_GRAVE | Grave accent ` |
| KEY_COMMA | Comma , |
| KEY_PERIOD | Period . |
| KEY_SLASH | Forward slash / |
| KEY_NONUSBACKSLASH | Non-US backslash |

### Numpad Keys

| Constant | Description |
|----------|-------------|
| KEY_NUMPAD_0 | Numpad 0 |
| KEY_NUMPAD_1 | Numpad 1 |
| KEY_NUMPAD_2 | Numpad 2 |
| KEY_NUMPAD_3 | Numpad 3 |
| KEY_NUMPAD_4 | Numpad 4 |
| KEY_NUMPAD_5 | Numpad 5 |
| KEY_NUMPAD_6 | Numpad 6 |
| KEY_NUMPAD_7 | Numpad 7 |
| KEY_NUMPAD_8 | Numpad 8 |
| KEY_NUMPAD_9 | Numpad 9 |
| KEY_NUMPAD_00 | Numpad 00 |
| KEY_NUMPAD_000 | Numpad 000 |
| KEY_NUMPAD_DIVIDE | Numpad divide |
| KEY_NUMPAD_MULTIPLY | Numpad multiply |
| KEY_NUMPAD_MINUS | Numpad minus |
| KEY_NUMPAD_PLUS | Numpad plus |
| KEY_NUMPAD_ENTER | Numpad enter |
| KEY_NUMPAD_PERIOD | Numpad decimal point |
| KEY_NUMPAD_EQUALS | Numpad equals |
| KEY_NUMPAD_COMMA | Numpad comma |
| KEY_NUMPAD_LEFTPAREN | Numpad left parenthesis |
| KEY_NUMPAD_RIGHTPAREN | Numpad right parenthesis |
| KEY_NUMPAD_LEFTBRACE | Numpad left brace |
| KEY_NUMPAD_RIGHTBRACE | Numpad right brace |
| KEY_NUMPAD_TAB | Numpad tab |
| KEY_NUMPAD_BACKSPACE | Numpad backspace |
| KEY_NUMPAD_A through KEY_NUMPAD_F | Numpad hex keys |
| KEY_NUMPAD_XOR | Numpad XOR |
| KEY_NUMPAD_POWER | Numpad power |
| KEY_NUMPAD_PERCENT | Numpad percent |
| KEY_NUMPAD_LESS | Numpad less than |
| KEY_NUMPAD_GREATER | Numpad greater than |
| KEY_NUMPAD_AMPERSAND | Numpad ampersand |
| KEY_NUMPAD_DBLAMPERSAND | Numpad double ampersand |
| KEY_NUMPAD_VERTICALBAR | Numpad vertical bar |
| KEY_NUMPAD_DBLVERTICALBAR | Numpad double vertical bar |
| KEY_NUMPAD_COLON | Numpad colon |
| KEY_NUMPAD_HASH | Numpad hash |
| KEY_NUMPAD_SPACE | Numpad space |
| KEY_NUMPAD_AT | Numpad at sign |
| KEY_NUMPAD_EXCLAM | Numpad exclamation |
| KEY_NUMPAD_PLUSMINUS | Numpad plus/minus |
| KEY_NUMPAD_CLEAR | Numpad clear |
| KEY_NUMPAD_CLEARENTRY | Numpad clear entry |
| KEY_NUMPAD_BINARY | Numpad binary |
| KEY_NUMPAD_OCTAL | Numpad octal |
| KEY_NUMPAD_DECIMAL | Numpad decimal |
| KEY_NUMPAD_HEXADECIMAL | Numpad hexadecimal |
| KEY_NUMPAD_MEMSTORE | Numpad memory store |
| KEY_NUMPAD_MEMRECALL | Numpad memory recall |
| KEY_NUMPAD_MEMCLEAR | Numpad memory clear |
| KEY_NUMPAD_MEMADD | Numpad memory add |
| KEY_NUMPAD_MEMSUBTRACT | Numpad memory subtract |
| KEY_NUMPAD_MEMMULTIPLY | Numpad memory multiply |
| KEY_NUMPAD_MEMDIVIDE | Numpad memory divide |

### System Keys

| Constant | Description |
|----------|-------------|
| KEY_PRINTSCREEN | Print screen |
| KEY_PAUSE | Pause |
| KEY_POWER | Power |
| KEY_SLEEP | Sleep |
| KEY_APPLICATION | Application/Menu key |
| KEY_EXECUTE | Execute |
| KEY_HELP | Help |
| KEY_MENU | Menu |
| KEY_SELECT | Select |
| KEY_STOP | Stop |
| KEY_AGAIN | Again/Redo |
| KEY_UNDO | Undo |
| KEY_CUT | Cut |
| KEY_COPY | Copy |
| KEY_PASTE | Paste |
| KEY_FIND | Find |
| KEY_MUTE | Mute |
| KEY_VOLUMEUP | Volume up |
| KEY_VOLUMEDOWN | Volume down |
| KEY_SYSREQ | System request |
| KEY_CANCEL | Cancel |
| KEY_CLEAR | Clear |

### Media Keys

| Constant | Description |
|----------|-------------|
| KEY_MEDIA_NEXT_TRACK | Next track |
| KEY_MEDIA_PREVIOUS_TRACK | Previous track |
| KEY_MEDIA_STOP | Media stop |
| KEY_MEDIA_PLAY | Media play |
| KEY_MEDIA_SELECT | Media select |
| KEY_MEDIA_EJECT | Media eject |
| KEY_MEDIA_REWIND | Media rewind |
| KEY_MEDIA_FAST_FORWARD | Media fast forward |

### Browser/Application Control Keys

| Constant | Description |
|----------|-------------|
| KEY_AC_SEARCH | App control search |
| KEY_AC_HOME | App control home |
| KEY_AC_BACK | App control back |
| KEY_AC_FORWARD | App control forward |
| KEY_AC_STOP | App control stop |
| KEY_AC_REFRESH | App control refresh |
| KEY_AC_BOOKMARKS | App control bookmarks |

### International Keys

| Constant | Description |
|----------|-------------|
| KEY_INTERNATIONAL1 through KEY_INTERNATIONAL9 | International key 1-9 |
| KEY_LANG1 through KEY_LANG9 | Language key 1-9 |

### Mobile Keys

| Constant | Description |
|----------|-------------|
| KEY_SOFTLEFT | Soft left button |
| KEY_SOFTRIGHT | Soft right button |
| KEY_CALL | Call button |
| KEY_ENDCALL | End call button |

### Special Constants

| Constant | Description |
|----------|-------------|
| KEY_UNKNOWN | Unknown/invalid key |
| KEY_SDL_PRIOR | SDL prior key (rarely used) |

## Joystick/Gamepad Constants

### Joystick Types (joystick_type enum)

| Constant | Description |
|----------|-------------|
| JOYSTICK_TYPE_UNKNOWN | Unknown controller type |
| JOYSTICK_TYPE_STANDARD | Standard gamepad |
| JOYSTICK_TYPE_XBOX360 | Xbox 360 controller |
| JOYSTICK_TYPE_XBOX1 | Xbox One controller |
| JOYSTICK_TYPE_PS3 | PlayStation 3 controller |
| JOYSTICK_TYPE_PS4 | PlayStation 4 controller |
| JOYSTICK_TYPE_PS5 | PlayStation 5 controller |
| JOYSTICK_TYPE_NINTENDO_SWITCH_PRO | Nintendo Switch Pro controller |
| JOYSTICK_TYPE_NINTENDO_SWITCH_JOYCON_LEFT | Nintendo Switch left Joy-Con |
| JOYSTICK_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT | Nintendo Switch right Joy-Con |
| JOYSTICK_TYPE_NINTENDO_SWITCH_JOYCON_PAIR | Nintendo Switch Joy-Con pair |

### Joystick Buttons (joystick_control_type enum)

| Constant | Description |
|----------|-------------|
| JOYSTICK_BUTTON_INVALID | Invalid button |
| JOYSTICK_BUTTON_A | A button (South) |
| JOYSTICK_BUTTON_B | B button (East) |
| JOYSTICK_BUTTON_X | X button (West) |
| JOYSTICK_BUTTON_Y | Y button (North) |
| JOYSTICK_BUTTON_BACK | Back/Select button |
| JOYSTICK_BUTTON_GUIDE | Guide/Home button |
| JOYSTICK_BUTTON_START | Start button |
| JOYSTICK_CONTROL_LEFT_STICK | Left stick button |
| JOYSTICK_CONTROL_RIGHT_STICK | Right stick button |
| JOYSTICK_CONTROL_LEFT_SHOULDER | Left shoulder/bumper |
| JOYSTICK_CONTROL_RIGHT_SHOULDER | Right shoulder/bumper |
| JOYSTICK_CONTROL_DPAD_UP | D-pad up |
| JOYSTICK_CONTROL_DPAD_DOWN | D-pad down |
| JOYSTICK_CONTROL_DPAD_LEFT | D-pad left |
| JOYSTICK_CONTROL_DPAD_RIGHT | D-pad right |
| JOYSTICK_BUTTON_MISC | Miscellaneous button |
| JOYSTICK_CONTROL_PADDLE1 through JOYSTICK_CONTROL_PADDLE4 | Paddle buttons |
| JOYSTICK_CONTROL_TOUCHPAD | Touchpad button |

### Joystick Bind Types (joystick_bind_type enum)

| Constant | Description |
|----------|-------------|
| JOYSTICK_BIND_TYPE_NONE | No binding |
| JOYSTICK_BIND_TYPE_BUTTON | Button binding |
| JOYSTICK_BIND_TYPE_AXIS | Axis binding |
| JOYSTICK_BIND_TYPE_HAT | Hat/D-pad binding |

### Joystick Power States (joystick_power_state enum)

| Constant | Description |
|----------|-------------|
| JOYSTICK_POWER_ERROR | Error getting power state |
| JOYSTICK_POWER_UNKNOWN | Unknown power state |
| JOYSTICK_POWER_ON_BATTERY | Running on battery |
| JOYSTICK_POWER_NO_BATTERY | No battery (wired) |
| JOYSTICK_POWER_CHARGING | Battery charging |
| JOYSTICK_POWER_CHARGED | Battery fully charged |

## BGT to NVGT Key Constant Migration

If you are porting code from BGT, note these key constant name changes:

| BGT Constant | NVGT Constant |
|--------------|---------------|
| KEY_PRIOR | KEY_PAGEUP |
| KEY_NEXT | KEY_PAGEDOWN |
| KEY_LCONTROL | KEY_LCTRL |
| KEY_RCONTROL | KEY_RCTRL |
| KEY_LWIN | KEY_LGUI |
| KEY_RWIN | KEY_RGUI |
| KEY_LMENU | KEY_LALT |
| KEY_RMENU | KEY_RALT |
| KEY_LBRACKET | KEY_LEFTBRACKET |
| KEY_RBRACKET | KEY_RIGHTBRACKET |
| KEY_NUMPADENTER | KEY_NUMPAD_ENTER |
| KEY_DASH | KEY_MINUS |

The `bgt_compat.nvgt` include provides aliases for the BGT names if you need backward compatibility.

## Example Usage

```NVGT
#include "speech.nvgt"

void main() {
    show_window("Key Tester");
    speak("Press keys to test them. Escape to exit.");
    
    while (true) {
        wait(5);
        
        if (key_pressed(KEY_ESCAPE)) break;
        
        // Letter keys
        if (key_pressed(KEY_A)) speak("A");
        if (key_pressed(KEY_B)) speak("B");
        
        // Function keys
        if (key_pressed(KEY_F1)) speak("F1");
        
        // Navigation
        if (key_pressed(KEY_PAGEUP)) speak("Page up");
        if (key_pressed(KEY_PAGEDOWN)) speak("Page down");
        
        // Modifiers
        if (key_down(KEY_LSHIFT)) {
            if (key_pressed(KEY_A)) speak("Shift A");
        }
        
        // Numpad
        if (key_pressed(KEY_NUMPAD_ENTER)) speak("Numpad enter");
    }
}
```
