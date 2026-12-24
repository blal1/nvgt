# valid
Indicates whether this process handle is valid.

`const bool process::valid;`

## Remarks:
The run function returns null when a program can't be started, so a process object that you receive from it is valid, and it stays so after the program has ended. To know whether the program is still running, use the running property.
