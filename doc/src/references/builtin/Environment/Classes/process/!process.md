# process
This class runs another program, and can exchange text with it.

`process@ run(const string[]&in args, int flags = 0, const string&in workdir = "");`

## Arguments:
* const string[]&in args: the program to run, followed by its arguments, each one in its own element.
* int flags = 0: a combination of values of the process_flags enum.
* const string&in workdir = "": the directory in which the program is started. If empty, it is the current directory of your game.

## Returns:
process@: the running program, or null if it could not be started.

## Remarks:
A process object can't be created directly: call the run function with an array. There is another version of run that takes a filename and a string of arguments, which is simpler if you only want to start a program and don't need its output.

As each argument has its own element, you don't have to add quotes around those that contain spaces.

This runs a program and not a command line. The commands that are a part of the command prompt of Windows, such as dir or echo, are not programs. To use them, run `cmd` with the arguments `/c` and the command. Never put a text that comes from a player or from the network in such a command, since it could contain other commands.

A program has three streams: stdin is the text that it reads, stdout is the text that it writes, and stderr is where it writes its error messages. By default, you have access to none of them. Ask for those you need with the PROCESS_PIPE_STDIN, PROCESS_PIPE_STDOUT and PROCESS_PIPE_STDERR flags. PROCESS_CAPTURE is short for the last two.

There are two traps:
* A program that reads its input until the end, such as sort, waits until you call `stdin.close()`.
* Only a small amount of output can wait to be read, usually a few kilobytes. After that, the program is paused until you read some of it. So if you call wait before you read the output, both programs can wait for each other forever. Call read first, which also waits for the end of the program, then wait to get the exit code. If you ask for stderr with a pipe of its own, you must read it too, so PROCESS_STDERR_TO_STDOUT is easier when a program can write a lot of errors.

BGT had no equivalent of this class, only the run function.

## Example:
```NVGT
void main() {
	process@ p = run({"sort"}, PROCESS_PIPE_STDIN | PROCESS_PIPE_STDOUT);
	if (@p == null) {
		alert("Error", "The program could not be started.");
		return;
	}
	p.stdin.write("banana\n");
	p.stdin.write("apple\n");
	p.stdin.write("cherry\n");
	p.stdin.close(); // Without this, sort would wait for more lines.
	string output = p.read();
	int exit_code = p.wait();
	alert("Exit code " + exit_code, output); // Displays apple, banana and cherry.
}
```
