# Virtual Keyboard (joyboard.nvgt)
This include lets a player type text with a game controller or the arrow keys, by moving around a spoken grid of keys. It was written by Tunmi13 Productions.

`#include "joyboard.nvgt"`

## Controls
* Move between keys: the arrow keys, or the D-pad or left stick of a controller. With a stick, each push moves by one key.
* Activate the selected key: enter, or the A button.
* Delete the character before the cursor: backspace, or the B button.
* Move the cursor within the text: ctrl+left and ctrl+right, or the right stick.
* Confirm: ctrl+enter, or the start button. The enter key of the grid does the same.
* Cancel: escape, or the back button.

## Remarks
The simplest way to use this include is the `joyboard_run` function, which only listens to the keyboard. To support a controller, create a `joyboard` object and call `configure_joystick` before `run`.

A window must have been shown with `show_window`, otherwise no input is received.

The include works on all platforms and needs no plugin. `joyboard_run()` and `run()` wait until the player is done. Call them in the main thread. If something has to go on in your game meanwhile, such as a network connection, set the `callback` property of a `joyboard` object.

## Example
```NVGT
#include "joyboard.nvgt"

void main() {
	show_window("Example");
	string name = joyboard_run("Enter your name");
	alert("Hello", name.empty() ? "You cancelled." : "You entered " + name);
}
```
