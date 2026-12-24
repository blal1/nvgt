# read
Waits for the end of the program and returns everything that it wrote to its standard output.

`string process::read();`

## Returns:
string: the output of the program, or an empty string if it wrote nothing or if its output is not available.

## Remarks:
The program must have been started with PROCESS_PIPE_STDOUT or PROCESS_CAPTURE.

This blocks your game until the program ends. To receive the output little by little, use the stdout property instead.

Call read before wait and not after it, otherwise both programs can block each other if there is a lot of output. The page of the process class explains this.

The error messages are not included, unless you add the PROCESS_STDERR_TO_STDOUT flag to PROCESS_PIPE_STDOUT.

The text is returned as the program wrote it. On Windows, many old programs don't use UTF-8, so accented letters may need string_recode.

## Example:
```NVGT
void main() {
	string[] command = {"echo", "Hello, World!"};
	if (system_is_windows) command = {"cmd", "/c", "echo Hello, World!"}; // On Windows, echo is not a program.
	process@ p = run(command, PROCESS_PIPE_STDOUT);
	if (@p == null) return;
	string output = p.read();
	alert("Output", output);
}
```
