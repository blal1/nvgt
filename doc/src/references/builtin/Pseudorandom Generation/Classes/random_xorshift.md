# random_xorshift
A generator that uses the XorShift+ algorithm, a variation of the linear feedback shift register (LFSR) generators. It produces 64 bits at a time.

1. `random_xorshift();`
2. `random_xorshift(uint seed);`
3. `random_xorshift(uint64 seed);`

## Remarks:
In addition to the methods of random_interface documented above, this class has a `next64()` method which returns all 64 bits of a generated number.

Because the seed can be either a uint or a uint64, a plain number such as `random_xorshift(12345)` is ambiguous and doesn't compile. Convert it, or pass a variable of the wanted type.

More information about the algorithm can be found here:
https://en.wikipedia.org/wiki/Xorshift

## Example:
```NVGT
void main() {
	random_xorshift r(uint64(12345));
	alert("32 bits", r.next());
	alert("64 bits", r.next64());
	alert("In a range", r.range(1, 6));
}
```
