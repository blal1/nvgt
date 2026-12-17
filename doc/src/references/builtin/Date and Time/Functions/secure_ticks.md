# secure_ticks
Get a speedhack-resistant millisecond timer value.

`uint64 secure_ticks();`

## Returns:
uint64: the number of milliseconds since program start, using a secure timer source.

## Remarks:
This function is equivalent to calling `ticks(true)`. It uses a timer source that is more resistant to manipulation by speedhack software.

The secure timer may be slightly slower to query than the regular timer, but provides better integrity for applications where accurate timing is critical, such as multiplayer games.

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
