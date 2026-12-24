# random_seed64
Returns 8 random bytes from the operating system, usually used for seeding random number generators.

`uint64 random_seed64();`

## Returns:
uint64: a random 64-bit value.

## Remarks:
This function uses the operating system's cryptographic random number generator to produce a seed value suitable for initializing pseudorandom number generators. Unlike the numbers from those generators, it can't be predicted from earlier results.

Only `random_xorshift` can make use of a 64-bit seed. For the other generators use `random_seed()`, which returns a 32-bit value. If you need more than 8 bytes, for example for a key, use `random_bytes()`.

## Example:
```NVGT
void main() {
	uint64 seed = random_seed64();
	alert("Seed", seed);
	random_xorshift generator(seed);
	alert("The first number for this seed", generator.range(1, 100));
}
```
