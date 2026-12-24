# keys_down
Get a list of all the keys that are being held down.

`int[]@ keys_down();`

## Returns:
int[]@: the codes of the keys that are held, or an empty array if there are none. They are values of the `key_code` enum.

## Remarks:
The keys are in order of their codes, not in the order they were pressed.

Calling this function doesn't use up any state, so you can call it as often as you like. To check a single key, `key_down()` is simpler. The list contains exactly the keys for which `key_down()` returns true, so a key that was marked as released with `insure_key_up()` is not in it.

Many keyboards can't report every combination of three or more held keys, so avoid controls that require it.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Hold some keys, then press enter to hear them. Press escape to exit.", true);
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (!key_pressed(KEY_RETURN)) continue;
		string names;
		int[]@ held = keys_down();
		for (uint i = 0; i < held.length(); i++) {
			if (held[i] == KEY_RETURN) continue;
			names += get_key_name(held[i]) + ". ";
		}
		screen_reader_output(names.empty() ? "No other keys are held." : names, true);
	}
}
```
