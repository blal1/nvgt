# valid
Indicates whether this process handle is valid.

`bool valid { get; }`

## Remarks:
A process handle becomes invalid if the process failed to launch or if the handle was otherwise corrupted. Always check this property (or check for null when using the run function) before attempting to interact with a process.
