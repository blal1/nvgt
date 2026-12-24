# insure_key_up
Forces a key to be considered released, even if it's physically held.

`bool insure_key_up(int key);`

## Arguments:
* int key: the key code to force up.

## Returns:
bool: true if the key was being held and is now marked as released, false otherwise.

## Remarks:
This function is useful when you want to ignore a key that the user is holding, particularly after displaying a dialog or switching contexts. It ensures that subsequent calls to `key_down()` for this key will return false until the key is physically released and pressed again, even while the operating system keeps repeating the held key. The key is also left out of `keys_down()`, and `key_repeating()` ignores its repeats.

`key_released()` doesn't return true because of this function, but it still does when the user really lets go of the key.

A key that is held by `simulate_key_down()` is released as well, until it is pressed or simulated again.

## Example:
```NVGT
void main() {
	show_window("Insure Key Up Demo");
	screen_reader_output("Hold space, then press enter.", true);
	while (!key_pressed(KEY_RETURN)) wait(5);
	insure_key_up(KEY_SPACE); // Stop detecting space until re-pressed
	screen_reader_output("Space is now forced up. Release and press again to detect it.", true);
	while (!key_pressed(KEY_SPACE)) wait(5);
	screen_reader_output("Space detected again!", true);
}
```
