# insure_key_up
Makes NVGT consider a key released even though the user is still holding it.

`bool insure_key_up(int key);`

## Arguments:
* int key: the key to consider released, one of the values in the `key_code` enum.

## Returns:
bool: true if the key was physically held and is now considered released, false otherwise.

## Remarks:
Use this when you want to ignore a key that the user is still holding, for example when one part of your game gives way to another. After the call, `key_down()` returns false for this key until it goes down again.

Beware that the operating system keeps repeating the last key that was pressed for as long as it is held, and NVGT treats such a repeat as the key going down again. If the user is holding the key you pass and hasn't pressed another one since, `key_down()` can therefore return true again a moment later. When it is important that the user lets go of a key first, wait for it instead, with a loop such as `while (key_down(KEY_SPACE)) wait(5);`.

`keys_down()` still lists the key while it is held. To release every key at once, see `reset_keyboard()`.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Hold space, then press enter while you are still holding it.", true);
	while (!key_pressed(KEY_RETURN)) wait(5);
	insure_key_up(KEY_SPACE); // Stop detecting space until it is pressed again.
	screen_reader_output("Space is now ignored. Release it and press it again.", true);
	while (!key_down(KEY_SPACE)) wait(5);
	alert("Finished", "Space was detected again.");
}
```
