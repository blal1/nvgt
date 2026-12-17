# simulate_key_up
Simulates releasing a key.

`bool simulate_key_up(int key);`

## Arguments:
* int key: the key code to simulate releasing.

## Returns:
bool: true if the key event was successfully posted, false otherwise.

## Remarks:
This function posts a key-up event to SDL's event queue, making it appear as if the user released the specified key. Use this after `simulate_key_down()` to complete a simulated key press.

## Example:
```NVGT
void main() {
	show_window("Key Simulation");
	// Simulate a quick press and release of the A key
	simulate_key_down(KEY_A);
	wait(50);
	simulate_key_up(KEY_A);
	screen_reader_output("Simulated pressing A", true);
}
```
