# Keyboard echo functions
Two small functions to let the user choose the keyboard echo mode in your own menus.

1. `uint audioform_change_keyboard_echo(int keyboard_echo, int dir = 1);`
2. `string audioform_keyboard_echo_string(int keyboard_echo);`

## Arguments (1):
* int keyboard_echo: the current mode (see `text_entry_speech_flags`).
* int dir = 1: 1 for the next mode, -1 for the previous one.

## Arguments (2):
* int keyboard_echo: the mode to describe.

## Returns (1):
uint: the new mode. After the last mode comes the first, and the other way around.

## Returns (2):
string: "characters", "words", "characters and words" or "none".

## Remarks:
The first function doesn't change anything by itself. Assign its result to `audioform_keyboard_echo`.

## Example
```NVGT
#include "form.nvgt"

void main() {
	audioform_keyboard_echo = audioform_change_keyboard_echo(audioform_keyboard_echo);
	alert("Keyboard echo", audioform_keyboard_echo_string(audioform_keyboard_echo)); // words
}
```
