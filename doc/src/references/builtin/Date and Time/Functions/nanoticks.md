# nanoticks
Get the number of nanoseconds elapsed since the program started.

`uint64 nanoticks();`

## Returns:
uint64: the number of nanoseconds since program start.

## Remarks:
This function provides the highest available timer resolution. One nanosecond is one billionth of a second (0.000000001 seconds).

Note that while the return value is in nanoseconds, the actual resolution depends on the underlying system timer and may not be exactly nanosecond-accurate on all platforms.

This function uses SDL's `SDL_GetTicksNS()` internally.

## Example:
```NVGT
void main() {
	uint64 start = nanoticks();
	
	// Time a very quick operation
	int x = 0;
	for (int i = 0; i < 100; i++)
		x += i;
	
	uint64 elapsed = nanoticks() - start;
	alert("Operation took", elapsed + " nanoseconds (" + (elapsed / 1000.0) + " us)");
}
```
