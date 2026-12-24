# join
Waits for the function running on the thread to finish.

1. `void join();`
2. `bool join(uint milliseconds);`

## Arguments (2):
* uint milliseconds: the longest time to wait.

## Returns (2):
bool: true if the thread has finished, false if it was still running when the time ran out.

## Remarks:
The calling thread does nothing else while it waits, so don't call the first version on the main thread of a game with a window unless the function is about to end: the window can't handle key presses or other events in the meantime.

If the thread was never started, both versions return immediately, the second one with true.
