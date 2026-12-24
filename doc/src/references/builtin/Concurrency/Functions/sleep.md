# sleep
Pause the main function and all coroutines for a while.

`void sleep(uint milliseconds);`

## Arguments:
* uint milliseconds: how long to pause.

## Remarks:
Use `wait()` instead in nearly every case. It pauses for the same time, but keeps the game window responsive and lets you read the keyboard, while `sleep()` processes no window or input events at all.

Coroutines all share this pause: whichever one calls `sleep()`, none of the others runs until the time is over, and neither does the main function.

In a function run by the thread class, a thread_pool or an async object, only that thread pauses, and `wake_up()` can end the pause early, as with `thread_sleep()`.

## Example:
```NVGT
#pragma console
void main() {
	timer t;
	sleep(250);
	println("At least 250 milliseconds have passed: " + t.elapsed);
}
```
