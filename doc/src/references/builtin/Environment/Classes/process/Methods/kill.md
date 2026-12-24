# kill
Terminates the process.

`bool process::kill(bool force = true);`

## Arguments:
* bool force = true: if true, forcefully terminates the process immediately. If false, sends a termination request that the process may handle gracefully.

## Returns:
bool: true if the termination signal was sent successfully, false otherwise.

## Remarks:
The program doesn't have the time to save anything when it is killed by force, so only do this if it doesn't answer.

On most platforms, a forced kill cannot be ignored by the target process. A non-forced kill may allow the process to perform cleanup operations before exiting, but the process may also choose to ignore it.

The function doesn't wait until the program has really ended. Call wait after it for that.

## Example:
```NVGT
void main() {
	// This would run for about 20 seconds.
	string count = system_is_windows ? "-n" : "-c";
	process@ p = run({"ping", count, "20", "127.0.0.1"}, PROCESS_PIPE_STDOUT);
	if (@p == null) return;
	alert("Running", p.running ? "yes" : "no"); // Displays yes.
	p.kill();
	p.wait();
	alert("Running", p.running ? "yes" : "no"); // Displays no.
}
```
