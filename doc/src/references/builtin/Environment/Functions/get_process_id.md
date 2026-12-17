# get_process_id
Returns the process ID of the current NVGT application.

`uint64 get_process_id();`

## Returns:
uint64: the process ID (PID) assigned by the operating system.

## Remarks:
The process ID is a unique identifier for the currently running process. This can be useful for logging, debugging, creating unique temporary files, or inter-process communication.

## Example:
```nvgt
void main() {
	uint64 pid = get_process_id();
	alert("Process Info", "This program is running with PID: " + pid);
}
```
