# stdin
A stream with which you can send text to the program.

`const datastream@ process::stdin;`

## Remarks:
This is null unless the program was started with PROCESS_PIPE_STDIN.

What you write is sent immediately. Most programs read their input line by line, so end each line with `\n`.

Call the close method of the stream when you have nothing more to write. Many programs read all of their input before they do anything, and would wait forever without this.

## Example:
```NVGT
void main() {
	process@ p = run({"sort"}, PROCESS_PIPE_STDIN | PROCESS_PIPE_STDOUT);
	if (@p == null) return;
	string[] names = {"Sam", "Alex", "Kim"};
	for (uint i = 0; i < names.length(); i++) p.stdin.write(names[i] + "\n");
	p.stdin.close(); // There is nothing more to sort.
	string output = p.read();
	alert("Sorted", output); // Displays Alex, Kim and Sam.
}
```
