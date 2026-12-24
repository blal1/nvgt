# secure_ticks
Get a speedhack-resistant millisecond timer value.

`uint64 secure_ticks();`

## Returns:
uint64: the number of milliseconds since program start, using a secure timer source.

## Remarks:
This function is equivalent to calling `ticks(true)`. The time comes from the system's wall clock, which speed hacking tools usually leave alone.

Because it follows the wall clock, the value jumps forward or backward if the system time is changed while the program runs. Use `ticks()` if that is a bigger concern to you than speed hacks.

## Example:
```NVGT
void main() {
	uint64 normal = ticks();
	uint64 secure = secure_ticks();
	
	// In normal conditions, these should be very close
	alert("Normal ticks", normal);
	alert("Secure ticks", secure);
	alert("Difference", (secure > normal ? secure - normal : normal - secure) + " ms");
}
```
