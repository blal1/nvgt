# timer_queue
A container for managing multiple named timers with callbacks.

The timer_queue class allows you to schedule callbacks to be executed after a specified delay, optionally repeating at regular intervals. Each timer is identified by a unique string ID.

## Constructor:
`timer_queue@`

## Properties:
* `const string failures`: contains error messages if any timer callbacks failed.

## Methods:
* `void set(const string&in timer_id, timer_callback@ callback, const string&in callback_data, uint64 milliseconds, bool repeating = false)`: set or replace a timer.
* `void set(const string&in timer_id, timer_callback@ callback, uint64 milliseconds, bool repeating = false)`: set or replace a timer without callback data.
* `uint64 elapsed(const string&in timer_id) const`: get milliseconds elapsed since the timer was last scheduled.
* `uint64 timeout(const string&in timer_id) const`: get the timer's timeout value.
* `bool exists(const string&in timer_id) const`: check if a timer exists.
* `bool restart(const string&in timer_id)`: restart a timer from zero.
* `bool is_repeating(const string&in timer_id) const`: check if a timer repeats.
* `bool set_timeout(const string&in timer_id, uint64 milliseconds, bool repeating = false)`: change a timer's timeout.
* `bool delete(const string&in timer_id)`: delete a timer.
* `void flush()`: clean up completed timers.
* `void reset()`: delete all timers.
* `string[]@ list_timers()`: get an array of all timer IDs.
* `uint size() const`: get the number of active timers.
* `bool loop(int max_timers = 0, int max_catchup_milliseconds = 100)`: process pending timer events.
* `uint64 ticks_to_next_event(uint64 max = 100) const`: get time until the next timer fires.

## Remarks:
The timer_queue uses a callback funcdef with the signature:
```
uint timer_callback(string timer_id, string user_data);
```

The callback's return value determines when the timer fires next:
* Return 0: use the original timeout value (for repeating timers) or stop (for non-repeating).
* Return > 0: fire again after that many milliseconds, regardless of the repeating setting.

You must call `loop()` regularly (typically in your main game loop) to process timer events. The max_timers parameter limits how many timers fire per loop call, and max_catchup_milliseconds limits how far behind timers can catch up if the loop wasn't called for a while.

## Example:
```NVGT
timer_queue timers;

uint on_tick(string id, string data) {
	screen_reader_speak("Timer " + id + " fired! Data: " + data, true);
	return 0; // Use default interval
}

void main() {
	// Create a one-shot timer
	timers.set("greeting", @on_tick, "Hello!", 1000, false);
	
	// Create a repeating timer
	timers.set("heartbeat", @on_tick, "beat", 2000, true);
	
	show_window("Timer Queue Demo");
	while (!key_pressed(KEY_ESCAPE)) {
		timers.loop();
		wait(10);
	}
}
```
