# Instance Management
This include provides the `instance` class, which tells you whether your game is already running. You can use it to prevent players from starting the game twice by accident, or to make a new copy wait until the old one has closed, for example after an update.

`#include "instance.nvgt"`

The include works on all platforms and needs no plugin. Create the object as a global variable, so that it exists until the program ends. There is nothing to call in a loop.

## Example
```NVGT
#include "instance.nvgt"

instance game_instance("com.example.my_game");

void main() {
	if (game_instance.is_already_running) {
		alert("My game", "The game is already running.");
		return;
	}
	show_window("My game");
	while (!key_pressed(KEY_ESCAPE)) wait(5);
}
```
