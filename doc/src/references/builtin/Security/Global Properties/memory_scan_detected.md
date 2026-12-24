# memory_scan_detected
Tells if a program seems to be scanning the memory of your game.

`const atomic_flag memory_scan_detected;`

## Remarks:
This only works on Windows. On other systems, the flag is never set.

Tools that modify games usually begin by reading all of their memory to find a value, such as the number of lives. The engine reserves a small block of memory that it never uses. If something has read or written that block since the last check, the flag is set.

The check happens each time wait or refresh_window is called, and the flag is cleared at the beginning of each check. So test it right after wait, in each iteration of your loop, by calling its test method.

This is a clue and not a proof. Other programs that read the memory of processes, such as an antivirus or a debugger, can set the flag too, and a cheating tool can avoid setting it. So don't punish a player because of a single detection.

## Example:
```NVGT
void main() {
	show_window("Memory scan detection");
	uint detections = 0;
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (memory_scan_detected.test()) detections++;
	}
	alert("Number of detections", detections);
}
```
