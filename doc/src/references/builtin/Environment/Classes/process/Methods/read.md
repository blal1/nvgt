# read
Reads all remaining output from the process's stdout stream.

`string read();`

## Returns:
string: the contents of stdout, or an empty string if the process handle is invalid or no data is available.

## Remarks:
This method is a convenience function that reads and returns all data from the process's standard output. It internally uses SDL's process output reading mechanism which may buffer the output.

For more control over reading, including the ability to read line-by-line or read while the process is still running, use the `stdout` property to access the underlying datastream directly.

Note that this method reads from stdout only. To capture stderr, either use `PROCESS_STDERR_TO_STDOUT` to merge them, or access the `stderr` property directly.

## Example:
```nvgt
void main() {
	process@ p = run({"echo", "Hello, World!"}, PROCESS_CAPTURE);
	if (@p == null) return;
	
	p.wait();
	string output = p.read();
	alert("Output", output);
}
```
