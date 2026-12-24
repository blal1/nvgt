# process_flags
This enum contains flags that control how a process is launched and what streams are connected when using the `run()` function to create a process object.

## Values:
* PROCESS_PIPE_STDIN: Connect the process's stdin to a writable datastream accessible via `process.stdin`.
* PROCESS_PIPE_STDOUT: Connect the process's stdout to a readable datastream accessible via `process.stdout`.
* PROCESS_PIPE_STDERR: Connect the process's stderr to a readable datastream accessible via `process.stderr`.
* PROCESS_STDERR_TO_STDOUT: Redirect stderr into stdout (ignored if PROCESS_PIPE_STDERR is set).
* PROCESS_BACKGROUND: Run the process in the background, detached from your game. Its exit code is then always reported as 0.
* PROCESS_WAIT: Used internally by the version of run that returns a bool. To wait for a process object, call its wait method.
* PROCESS_FAIL_EXCEPTION: Throw an exception if the process fails to launch instead of returning null.
* PROCESS_CAPTURE: Convenience flag equivalent to `PROCESS_PIPE_STDOUT | PROCESS_PIPE_STDERR`.

## Remarks:
Flags can be combined using the bitwise OR operator (`|`). The most common combination for capturing a command's output is `PROCESS_CAPTURE`, which pipes both stdout and stderr.

When piping stdin (`PROCESS_PIPE_STDIN`), remember that you must close the stdin stream when done writing to signal EOF to the child process. Many command-line programs wait for EOF before processing their input.

When you pipe stdout or stderr, read the streams before you call wait. The page of the process class explains why.

## Example:
```NVGT
void main() {
	// Capture output with stdin pipe for interactive use
	process@ p = run({"sort"}, PROCESS_PIPE_STDIN | PROCESS_PIPE_STDOUT);
	if (@p == null) return;

	p.stdin.write("line 3\nline 1\nline 2\n");
	p.stdin.close();  // Signal EOF

	string output = p.read();
	alert("Result", output);
}
```
