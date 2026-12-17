# wait
Blocks until the process exits and returns its exit code.

`int wait();`

## Returns:
int: the exit code of the process, or -1 if the process handle is invalid.

## Remarks:
This method blocks the calling thread until the child process terminates. It is important to call wait() on any process you spawn to properly clean up system resources associated with the process.

If you need non-blocking behavior, check the `running` property before calling wait(), or use a timer-based polling loop.

## Example:
```nvgt
void main() {
	process@ p = run({"ping", "-n", "2", "localhost"}, PROCESS_CAPTURE);
	if (@p == null) return;
	
	// Wait for ping to complete
	int exit_code = p.wait();
	
	alert("Done", "Process exited with code: " + exit_code);
}
```
