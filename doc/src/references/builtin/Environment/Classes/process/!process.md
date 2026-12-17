# process
The process class allows you to launch and interact with external processes, including piping data to their standard input and reading from their standard output and error streams.

```nvgt
process@ run(const string[]& in args, int flags = 0, const string& in workdir = "");
```

## Arguments:
* const string[]& in args: an array of strings where the first element is the program to execute and subsequent elements are command-line arguments.
* int flags = 0: a bitmask of process_flags controlling how the process is launched and what streams are connected.
* const string& in workdir = "": optional working directory for the process. If empty, inherits the current directory.

## Returns:
process@: a handle to the launched process, or null if the launch failed.

## Remarks:
The process class provides a modern way to spawn and control external programs. Unlike the simpler `run()` function that just launches a program and optionally waits for it, this class gives you full control over the process's standard streams.

When you need to send data to a child process's stdin, use the `PROCESS_PIPE_STDIN` flag and write to the `stdin` property. Crucially, you must call `process.stdin.close()` when done writing to signal EOF to the child process, otherwise programs that read until EOF (like `sort`, `cat`, or many command-line tools) will hang indefinitely waiting for more input.

The process holds references to its stream handles internally. You can safely store a reference to `process.stdin`, `process.stdout`, or `process.stderr` and use it even after releasing the process handle, though the underlying pipe may become invalid once the process terminates.

## Example:
```nvgt
void main() {
	// Launch the sort command with stdin/stdout pipes
	process@ p = run({"sort"}, PROCESS_PIPE_STDIN | PROCESS_CAPTURE);
	if (@p == null) {
		alert("Error", "Failed to launch process");
		return;
	}
	
	// Write unsorted lines to the process
	p.stdin.write("banana\n");
	p.stdin.write("apple\n");
	p.stdin.write("cherry\n");
	
	// IMPORTANT: Close stdin to signal EOF, otherwise sort will wait forever
	p.stdin.close();
	
	// Wait for the process to finish and read sorted output
	p.wait();
	string output = p.read();
	
	alert("Sorted Output", output);
	// Output will be: apple\nbanana\ncherry\n
}
```
