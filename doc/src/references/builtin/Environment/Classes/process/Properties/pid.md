# pid
Returns the process ID of the running process.

`const int64 process::pid;`

## Remarks:
The process ID (PID) is a unique identifier assigned by the operating system to each running process. It can be given to another program after the process has ended. This can be useful for logging, debugging, or interacting with the process through other system APIs.

Returns -1 if the process handle is invalid.
