# kill
Terminates the process.

`bool kill(bool force = true);`

## Arguments:
* bool force = true: if true, forcefully terminates the process immediately. If false, sends a termination request that the process may handle gracefully.

## Returns:
bool: true if the termination signal was sent successfully, false otherwise.

## Remarks:
On most platforms, a forced kill cannot be ignored by the target process. A non-forced kill may allow the process to perform cleanup operations before exiting, but the process may also choose to ignore it.

After calling kill(), you should still call wait() to clean up the process handle and retrieve the exit code.
