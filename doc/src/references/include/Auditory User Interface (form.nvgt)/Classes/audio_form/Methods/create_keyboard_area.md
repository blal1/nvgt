# create_keyboard_area
Creates a keyboard area, which is a control that leaves most keys to your program, and adds it to the form.

`int audio_form::create_keyboard_area(string caption);`

## Arguments:
* string caption: the label of the keyboard area. An ampersand (`&`) before a letter or digit makes alt plus that character a shortcut that focuses the area.

## Returns:
int: the control index of the new keyboard area, or -1 if there was an error. To get error information, see `audio_form::get_last_error();`.

## Remarks:
A keyboard area lets you put a game board, a map or a control of your own invention among the other controls of a form. While it's focused, your loop handles the keys and speaks the results.

The form still handles tab, shift+tab, the shortcuts with alt, control to silence speech, and escape if there is a cancel button. Everything else is yours, including enter, space and the arrow keys. If you need control itself, use `key_down` or check `key_pressed` before calling `monitor`, because `monitor` consumes the key press.

`monitor` also empties the buffer of typed characters whenever a control is focused. If you want to use `get_characters` for the area, call it before `monitor`.

## Example
```NVGT
#include "form.nvgt"

void main() {
	show_window("Keyboard area");
	audio_form f;
	f.create_window("Tiny map", false);
	int board = f.create_keyboard_area("&Map");
	int close = f.create_button("Close", false, true);
	f.focus(board);
	int x = 0, y = 0;
	while (!f.is_pressed(close)) {
		wait(5);
		f.monitor();
		if (f.get_current_focus() != board) continue;
		int old_x = x, old_y = y;
		if (key_repeating(KEY_LEFT)) x--;
		if (key_repeating(KEY_RIGHT)) x++;
		if (key_repeating(KEY_UP)) y++;
		if (key_repeating(KEY_DOWN)) y--;
		if (x != old_x or y != old_y) speak(x + ", " + y);
		if (key_pressed(KEY_RETURN)) speak("Nothing here");
	}
}
```
