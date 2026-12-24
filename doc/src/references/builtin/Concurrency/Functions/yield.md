# yield
Pause the current coroutine and let the next one run.

`void yield();`

## Remarks:
The code that called this function continues after the call once every other coroutine has had its turn. The main function takes part in this like any coroutine, so a game that uses coroutines should call `yield()` in its main loop. `wait()` doesn't do so.

If there are no other coroutines, the function returns and nothing else happens. It doesn't sleep, so a loop that only yields uses all of the processor time it can get. Keep calling `wait()` in your main loop too.

This function has nothing to do with threads. To give up the processor to another thread, use `thread_yield()`.

## Example:
```NVGT
#pragma console
bool ready = false;

void prepare(dictionary@ args) {
	for (int i = 1; i <= 3; i++) {
		println("Preparing step " + i);
		yield();
	}
	ready = true;
}

void main() {
	create_coroutine(prepare, null);
	while (!ready) {
		println("The main loop goes on.");
		yield();
		wait(5);
	}
	println("Ready!");
}
```
