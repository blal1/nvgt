# reset_keyboard
Clears all keyboard state, releasing all keys.

`void reset_keyboard();`

## Remarks:
This function resets all keyboard state as if all keys were released. Use it when switching between game states or after displaying dialogs to prevent keys that were held during the transition from affecting the new state.

This function is called automatically when your game window loses focus.

## Example:
```NVGT
void main() {
	show_window("Reset Demo");
	screen_reader_output("Hold any keys, then press enter.", true);
	while (!key_pressed(KEY_RETURN)) wait(5);
	screen_reader_output(total_keys_down() + " keys held.", true);
	reset_keyboard();
	screen_reader_output("After reset: " + total_keys_down() + " keys held.", true);
}
```
