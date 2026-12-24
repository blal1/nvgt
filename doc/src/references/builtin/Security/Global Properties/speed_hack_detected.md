# speed_hack_detected
Tells if a tool that changes the speed of the game seems to be in use.

`const atomic_flag speed_hack_detected;`

## Remarks:
This only works on Windows. On other systems, the flag is never set, and most of the checks are skipped under Wine.

Such tools make a game faster or slower by replacing the functions of the system that measure time. The engine looks at the first instructions of these functions each time wait or refresh_window is called, and sets the flag if they seem to have been replaced. It also sets the flag when the library of a well known tool is loaded into the game.

Unlike memory_scan_detected, this flag is not cleared at each check. Once it has been set, it normally stays so, except if the library of the tool is unloaded.

This is a clue and not a proof. Some legitimate programs also replace these functions, for example to record or to test games, and a cheating tool can hide itself. In an online game, the server should measure time itself and refuse the actions that come too fast.

## Example:
```NVGT
void main() {
	show_window("Speed hack detection");
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (speed_hack_detected.test()) {
			alert("Warning", "The clock of this game seems to have been modified. Your score will not be saved.");
			break;
		}
	}
}
```
