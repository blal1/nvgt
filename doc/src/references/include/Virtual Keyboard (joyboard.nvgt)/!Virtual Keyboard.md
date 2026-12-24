# Virtual Keyboard (joyboard.nvgt)
This include lets a player type text with a game controller or the arrow keys, by moving around a spoken grid of keys. It was written by Tunmi13 Productions.

## Controls
| Action | Keyboard | Controller |
| --- | --- | --- |
| Move between keys | Arrow keys | D-pad or left stick |
| Activate the selected key | Enter | A |
| Delete the character before the cursor | Backspace | B |
| Move the cursor within the text | Ctrl+left and ctrl+right | Right stick |
| Confirm | Ctrl+enter, or the enter key of the grid | Start |
| Cancel | Escape | Back |

## Remarks
The simplest way to use this include is the `joyboard_run` function, which only listens to the keyboard. To support a controller, create a `joyboard` object and call `configure_joystick` before `run`.

A window must have been shown with `show_window`, otherwise no input is received.
