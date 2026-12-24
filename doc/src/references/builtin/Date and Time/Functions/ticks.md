# ticks
Get the number of milliseconds elapsed since the program started.

`uint64 ticks(bool secure = false);`

## Arguments:
* bool secure = false: if true, use a secure (speedhack-resistant) timer source.

## Returns:
uint64: the number of milliseconds since program start.

## Remarks:
The value on its own has little meaning. Call this function twice and subtract the first result from the second to find out how much time has passed in between. The timer class does this for you and is easier to use in most cases.

When secure is false (the default), a clock is used that only ever moves forward, but which speed hacking tools can tamper with. When secure is true, the time comes from the system's wall clock, which such tools usually leave alone. The drawback is that the result jumps if the system time is changed while the program runs. The two clocks are separate, so never subtract a normal value from a secure one.

The `speedhack_protection` property only affects the timer class, not this function.

## Example:
```NVGT
void main() {
	uint64 start = ticks();
	
	// Do some work
	wait(1000);
	
	uint64 elapsed = ticks() - start;
	alert("Elapsed time", elapsed + " ms");
	
	// Secure timing
	uint64 secure_start = ticks(true);
	wait(500);
	uint64 secure_elapsed = ticks(true) - secure_start;
	alert("Secure elapsed", secure_elapsed + " ms");
}
```
