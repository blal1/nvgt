# stdout
A stream from which you can read what the program writes.

`const datastream@ process::stdout;`

## Remarks:
This is null unless the program was started with PROCESS_PIPE_STDOUT, or with PROCESS_CAPTURE which includes it.

Use it to receive the output while the program is running. If you only want all of the output at the end, the read method of the process is simpler.

Call the read method of this stream regularly, without arguments. It doesn't wait: it returns what the program has written since the last time, which can be an empty string, or a part of a line. So add each piece to a string, and take complete lines out of it, as the example does. When the program has ended, read one last time, because it may have written something just before.

Methods that expect a certain quantity of data, such as read_line, don't wait either. They return what is there, so if the program has not finished a line yet, read_line returns the beginning of it as if it were a whole line, or an empty string. You can call them again later and receive new text once it has arrived.

## Example:
```NVGT
void main() {
	string count = system_is_windows ? "-n" : "-c";
	process@ p = run({"ping", count, "3", "127.0.0.1"}, PROCESS_PIPE_STDOUT);
	if (@p == null) return;
	string received;
	int lines = 0;
	bool finished = false;
	while (!finished) {
		wait(5); // A game would continue to handle its keys and sounds here.
		finished = !p.running; // Checked before reading, so that the end of the output isn't missed.
		received += p.stdout.read();
		int end = received.find("\n");
		while (end > -1) {
			string line = received.substr(0, end);
			received.erase(0, end + 1);
			line.trim_whitespace_right_this();
			if (!line.empty()) lines++; // Here you could speak the line.
			end = received.find("\n");
		}
	}
	alert("Exit code " + p.wait(), lines + " lines were received");
}
```
