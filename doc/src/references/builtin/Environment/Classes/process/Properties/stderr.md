# stderr
A stream from which you can read the error messages of the program.

`const datastream@ process::stderr;`

## Remarks:
This is null unless the program was started with PROCESS_PIPE_STDERR, or with PROCESS_CAPTURE which includes it.

If you don't need to distinguish errors from normal output, combine PROCESS_PIPE_STDOUT with PROCESS_STDERR_TO_STDOUT and only use stdout. This is also safer when a program writes a lot of errors, because you then have a single stream to read.

## Example:
```NVGT
void main() {
	string[] command = {"sh", "-c", "echo normal; echo wrong 1>&2"};
	if (system_is_windows) command = {"cmd", "/c", "echo normal& echo wrong 1>&2"};
	process@ p = run(command, PROCESS_CAPTURE);
	if (@p == null) return;
	string output = p.read();
	string errors = p.stderr.read();
	alert("Output", output); // Displays normal.
	alert("Errors", errors); // Displays wrong.
}
```
