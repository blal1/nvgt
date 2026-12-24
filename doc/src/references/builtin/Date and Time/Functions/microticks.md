# microticks
Get the number of microseconds elapsed since the program started.

`uint64 microticks(bool secure = false);`

## Arguments:
* bool secure = false: if true, use a secure (speedhack-resistant) timer source.

## Returns:
uint64: the number of microseconds since program start.

## Remarks:
This is the same as `ticks()` with 1000 times the precision, for measuring very short durations.

One microsecond is one millionth of a second (0.000001 seconds), or one thousandth of a millisecond.

The secure parameter behaves the same as in `ticks()`.

## Example:
```NVGT
void main() {
	uint64 start = microticks();
	
	// Time a quick operation
	for (int i = 0; i < 10000; i++) {
		// Some work
	}
	
	uint64 elapsed = microticks() - start;
	alert("Operation took", elapsed + " microseconds");
}
```
