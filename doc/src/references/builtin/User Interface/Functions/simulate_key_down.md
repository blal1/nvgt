# simulate_key_down
Simulates pressing a key down.

`bool simulate_key_down(int key);`

## Arguments:
* int key: the key code to simulate pressing.

## Returns:
bool: true if the key event was successfully posted, false otherwise.

## Remarks:
This function posts a key-down event to SDL's event queue, making it appear as if the user pressed the specified key. The simulated key press will be detected by `key_pressed()`, `key_down()`, and related functions.

The simulated key will remain "held" until you call `simulate_key_up()` for the same key.

Use this for automated testing, tutorials, or input remapping.

## Example:
```NVGT
void main() {
	show_window("Simulate Key Demo");
	screen_reader_output("Simulating space bar press...", true);
	simulate_key_down(KEY_SPACE);
	wait(100);
	if (key_down(KEY_SPACE))
		screen_reader_output("Space is detected as held!", true);
	simulate_key_up(KEY_SPACE);
}
```
