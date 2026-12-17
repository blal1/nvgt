# stdin
Returns a datastream for writing to the process's standard input.

`datastream@ stdin { get; }`

## Remarks:
This property returns a writable datastream connected to the child process's stdin pipe. It is only available when the process was launched with the `PROCESS_PIPE_STDIN` flag.

**Important:** When you are done writing data, you must call `stdin.close()` to signal end-of-file (EOF) to the child process. Many programs (like `sort`, `cat`, filters, and other command-line utilities) read from stdin until EOF before producing output. If you don't close stdin, these programs will hang indefinitely waiting for more input.

The returned datastream has `autoflush` enabled by default, meaning writes are sent to the pipe immediately without manual flushing.

## Example:
```nvgt
void main() {
	process@ p = run({"sort"}, PROCESS_PIPE_STDIN | PROCESS_CAPTURE);
	if (@p == null) return;
	
	// Write data
	p.stdin.write("zebra\n");
	p.stdin.write("apple\n");
	
	// Close to signal EOF - this is essential!
	p.stdin.close();
	
	p.wait();
	alert("Sorted", p.read());
}
```
