# simulate_key_up
Makes NVGT behave as if the user had released a key.

`bool simulate_key_up(int key);`

## Arguments:
* int key: the key to release, one of the values in the `key_code` enum.

## Returns:
bool: true if the release was added to the events waiting to be processed, false if the key code is invalid, no window has been shown, the key is forced by `force_key_down()` or `force_key_up()`, or the event was refused.

## Remarks:
Call this function after `simulate_key_down()` to finish the simulated key press, otherwise the key stays held. The release is reported by `key_released()` and the `on_key_release` event once events are processed, which happens in `wait()` or `refresh_window()`.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	simulate_key_down(KEY_A);
	wait(500);
	bool was_held = key_down(KEY_A);
	simulate_key_up(KEY_A);
	wait(5); // Process the release.
	alert("Result", "While simulated: " + (was_held ? "held" : "up") + ". Afterwards: " + (key_down(KEY_A) ? "held" : "up") + ".");
}
```
