# running
Indicates whether the process is still running.

`const bool process::running;`

## Remarks:
This property checks the current state of the process without blocking. It returns true if the process is still executing, or false if it has terminated or was never started successfully.

Use this property for non-blocking polling to check if a process has completed before calling wait().

## Example:
```NVGT
void main() {
	string count = system_is_windows ? "-n" : "-c";
	process@ p = run({"ping", count, "3", "127.0.0.1"}, PROCESS_BACKGROUND);
	if (@p == null) return;

	while (p.running) {
		wait(5); // A game would continue to handle its keys and sounds here.
	}

	alert("Done", "Process has finished");
}
```
