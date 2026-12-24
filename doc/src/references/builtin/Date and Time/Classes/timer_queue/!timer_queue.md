# timer_queue
A set of named timers that call a function of yours when their time is up.

`timer_queue();`

## Remarks:
With the timer class, your program has to check each timer itself. A timer_queue turns that around: you register a function together with a delay, and the queue calls the function once the delay has passed. That is convenient for events such as "open the door in 3 seconds" or "play an ambience every 20 seconds", because the code that starts the event doesn't need to keep track of it.

Nothing happens in the background. The functions are only called from within `loop()`, so call it regularly, usually once per iteration of your main game loop.

Each timer has an ID, which is any string you like. Setting a timer with an ID that already exists replaces that timer.

A callback must match this definition:

```
uint timer_callback(string timer_id, string user_data);
```

It receives the ID of the timer and the string that was given to `set()`. Its return value determines what happens next:

* 0: a repeating timer fires again after its usual timeout, and any other timer is removed.
* Greater than 0: the timer fires again after this many milliseconds, whether it repeats or not.

If a callback throws an exception, no error is shown to the user and the timer is removed. Use a try/catch block within the callback if you need to know about such errors, as the `failures` property doesn't contain them.

A callback may set, change or delete any timer in the queue, including the one that called it.

The queue measures time in steps, which happen when you call `loop()`. See `loop()` and `flush()` for what this means when your program has been busy with something else, like loading sounds.

## Example:
```NVGT
timer_queue timers;
uint on_greeting(string id, string data) {
	screen_reader_speak(data, true);
	return 0; // This timer doesn't repeat, so it is removed now.
}
uint on_heartbeat(string id, string data) {
	screen_reader_speak("beat", true);
	return 0; // This timer repeats, so it fires again after the usual 2 seconds.
}
uint on_footstep(string id, string data) {
	screen_reader_speak("step", true);
	return random(3000, 6000); // Fire again after a different delay each time.
}
void main() {
	show_window("Timer queue demo, press escape to exit");
	timers.set("greeting", on_greeting, "Hello!", 1000);
	timers.set("heartbeat", on_heartbeat, 2000, true);
	timers.set("footstep", on_footstep, 3000);
	while (!key_pressed(KEY_ESCAPE)) {
		timers.loop();
		wait(5);
	}
}
```
