# process_flags
This enum contains flags that control how a process is launched and what streams are connected when using the `run()` function to create a process object.

## Values:
* PROCESS_PIPE_STDIN: Connect the process's stdin to a writable datastream accessible via `process.stdin`.
* PROCESS_PIPE_STDOUT: Connect the process's stdout to a readable datastream accessible via `process.stdout`.
* PROCESS_PIPE_STDERR: Connect the process's stderr to a readable datastream accessible via `process.stderr`.
* PROCESS_STDERR_TO_STDOUT: Redirect stderr into stdout (ignored if PROCESS_PIPE_STDERR is set).
* PROCESS_BACKGROUND: Run the process detached from the console.
* PROCESS_WAIT: Block until the process exits (used internally by the bool run() overload).
* PROCESS_FAIL_EXCEPTION: Throw an exception if the process fails to launch instead of returning null.
* PROCESS_CAPTURE: Convenience flag equivalent to `PROCESS_PIPE_STDOUT | PROCESS_PIPE_STDERR`.

## Remarks:
Flags can be combined using the bitwise OR operator (`|`). The most common combination for capturing a command's output is `PROCESS_CAPTURE`, which pipes both stdout and stderr.

When piping stdin (`PROCESS_PIPE_STDIN`), remember that you must close the stdin stream when done writing to signal EOF to the child process. Many command-line programs wait for EOF before processing their input.

## Example:
```nvgt
void main() {
	// Capture output with stdin pipe for interactive use
	process@ p = run({"sort"}, PROCESS_PIPE_STDIN | PROCESS_CAPTURE);
	if (@p == null) return;
	
	p.stdin.write("line 3\nline 1\nline 2\n");
	p.stdin.close();  // Signal EOF
	
	p.wait();
	alert("Result", p.read());
}
```
