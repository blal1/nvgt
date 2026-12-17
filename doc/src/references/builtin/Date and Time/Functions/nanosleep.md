# nanosleep
Sleep for a specified number of nanoseconds.

`void nanosleep(uint64 ns);`

## Arguments:
* uint64 ns: the number of nanoseconds to sleep.

## Remarks:
This function provides a high-precision sleep capability for when you need more control over timing than `wait()` provides.

Note that the actual sleep duration may be slightly longer than requested due to operating system scheduling. The minimum actual sleep duration depends on the system's timer resolution.

For most game loops, the standard `wait()` function (which takes milliseconds) is sufficient and more convenient.

This function uses SDL's `SDL_DelayNS()` internally.

## Example:
```NVGT
void main() {
	uint64 start = nanoticks();
	
	// Sleep for 10 milliseconds using nanosleep
	nanosleep(10000000); // 10 million nanoseconds = 10 ms
	
	uint64 elapsed = nanoticks() - start;
	alert("Actually slept", (elapsed / 1000000.0) + " milliseconds");
}
```
