# wait
Blocks until the program ends and returns its exit code.

`int process::wait();`

## Returns:
int: the exit code of the program, or -1 if the object is not valid.

## Remarks:
Most programs return 0 when everything went well, and another number for an error.

Your game does nothing else while it waits, so its window stops answering. If the program can take some time, check the running property in your game loop instead, and call wait when it is false.

If you asked for the output of the program, read it before you call this, otherwise both programs can block each other. The page of the process class explains this.

The exit code of a program that was started with PROCESS_BACKGROUND is not known, and is always 0.

## Example:
```NVGT
void main() {
	string[] command = {"sh", "-c", "exit 3"};
	if (system_is_windows) command = {"cmd", "/c", "exit 3"};
	process@ p = run(command);
	if (@p == null) return;
	int exit_code = p.wait();
	alert("The program returned", exit_code); // Displays 3.
}
```
