# stdout
Returns a datastream for reading from the process's standard output.

`datastream@ stdout { get; }`

## Remarks:
This property returns a readable datastream connected to the child process's stdout pipe. It is available when the process was launched with `PROCESS_PIPE_STDOUT` or `PROCESS_CAPTURE` flags.

You can read from this stream while the process is running to handle output incrementally, or wait until the process terminates and read all output at once.

For simple cases where you just want all stdout content after the process exits, the `read()` method provides a more convenient alternative.

## Example:
```nvgt
void main() {
	process@ p = run({"ping", "-n", "3", "localhost"}, PROCESS_CAPTURE);
	if (@p == null) return;
	
	// Read output line by line as it arrives
	while (p.running or p.stdout.available > 0) {
		string line = p.stdout.read_line();
		if (line.length() > 0)
			screen_reader_speak(line, true);
		wait(50);
	}
}
```
