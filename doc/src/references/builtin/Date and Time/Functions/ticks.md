# ticks
Get the number of milliseconds elapsed since the program started.

`uint64 ticks(bool secure = false);`

## Arguments:
* bool secure: if true, use a secure (speedhack-resistant) timer source.

## Returns:
uint64: the number of milliseconds since program start.

## Remarks:
This function provides a high-resolution monotonic timer useful for measuring elapsed time. The timer starts when the program begins execution.

When secure is false (the default), the function uses a fast clock that may be susceptible to manipulation by speedhack software. When secure is true, it uses a timer source that is more resistant to manipulation but may be slower to query.

For applications where timing integrity is important (like multiplayer games), consider using `secure_ticks()` or passing true to this function.

The global `speedhack_protection` variable controls the default behavior of the `timer` class.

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
