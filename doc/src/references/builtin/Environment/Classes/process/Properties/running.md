# running
Indicates whether the process is still running.

`bool running { get; }`

## Remarks:
This property checks the current state of the process without blocking. It returns true if the process is still executing, or false if it has terminated or was never started successfully.

Use this property for non-blocking polling to check if a process has completed before calling wait().

## Example:
```nvgt
void main() {
	process@ p = run({"ping", "-n", "5", "localhost"}, PROCESS_BACKGROUND);
	if (@p == null) return;
	
	// Poll until the process completes
	while (p.running) {
		wait(100);  // Don't spin too fast
	}
	
	alert("Done", "Process has finished");
}
```
