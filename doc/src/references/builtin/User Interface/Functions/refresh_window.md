# refresh_window
Updates the game window, polling it for any new events and responding to messages from the operating system.

`void refresh_window();`

## Remarks:
You do not need to call this function yourself so long as you use the recommended wait() function in your game's loops, as wait() implicitly calls this function. We provide refresh_window() separately in case you want to use a different sleeping mechanism such as nanosleep, or in case you have a long computation and want to keep the window responsive while it runs.

Windows need a constant stream of communication between the operating system and the program that created them. If a window stops handling such communications for even a few seconds, the operating system decides that it has stopped working and begins reporting that the application is not responding.

Each call does the following:
* It updates the state of gamepads.
* It shows what has been drawn into the window since the last call.
* If `legacy_input_mode` is off, it forgets the key presses and releases of the previous frame.
* It receives all new input, updates the states of functions like key_pressed and get_characters, and calls the listeners of events such as `on_key_press`.

This means that calling this function without checking for input afterwards can lose input: always when `legacy_input_mode` is off, and for the pressed and released state of gamepad buttons in both modes.

For the main game window, the first refresh presents an initial black frame if nothing has been drawn yet. The same happens after showing a hidden window if no new drawing is pending. Later refreshes present only drawing that has not already been shown. If you call `game_window.present()` yourself, the next `wait()` or `refresh_window()` will not present that frame a second time. A window that has never been drawn to is painted black again whenever the system uncovers or resizes it, but if your game draws its own graphics, it should draw them again after such changes.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	screen_reader_output("Counting prime numbers. Press escape to stop.", true);
	int count = 0;
	int number = 2;
	while (number < 300000) {
		bool is_prime = true;
		for (int i = 2; i * i <= number; i++) {
			if (number % i == 0) {
				is_prime = false;
				break;
			}
		}
		if (is_prime) count++;
		number++;
		if (number % 1000 == 0) {
			refresh_window(); // Keep the window alive without slowing down the work.
			if (key_pressed(KEY_ESCAPE)) break;
		}
	}
	alert("Result", "There are " + count + " prime numbers below " + number + ".");
}
```
