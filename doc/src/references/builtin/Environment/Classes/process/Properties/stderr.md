# stderr
Returns a datastream for reading from the process's standard error.

`datastream@ stderr { get; }`

## Remarks:
This property returns a readable datastream connected to the child process's stderr pipe. It is only available when the process was launched with the `PROCESS_PIPE_STDERR` flag.

If you want to merge stderr into stdout instead of handling them separately, use the `PROCESS_STDERR_TO_STDOUT` flag instead of `PROCESS_PIPE_STDERR`.

## Example:
```nvgt
void main() {
	// Launch a command that might produce errors
	process@ p = run({"git", "status"}, PROCESS_CAPTURE | PROCESS_PIPE_STDERR);
	if (@p == null) return;
	
	p.wait();
	
	string errors = p.stderr.read();
	if (errors.length() > 0)
		alert("Errors", errors);
	else
		alert("Output", p.read());
}
```
