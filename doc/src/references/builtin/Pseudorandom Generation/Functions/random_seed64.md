# random_seed64
Generate a cryptographically secure 64-bit random seed.

`uint64 random_seed64();`

## Returns:
uint64: a cryptographically secure random 64-bit value.

## Remarks:
This function uses the operating system's cryptographic random number generator to produce a seed value suitable for initializing pseudorandom number generators.

Unlike the pseudorandom generators (`random_pcg`, `random_well`, etc.), this function produces true random values that cannot be predicted, making it ideal for generating seeds, cryptographic nonces, or any application requiring unpredictable random values.

For shorter seeds, use `random_seed()` which returns a 32-bit value.

## Example:
```NVGT
void main() {
	// Generate a secure seed
	uint64 seed = random_seed64();
	alert("Secure seed", seed);
	
	// Use it to initialize a generator
	random_xorshift@ rng = random_xorshift(seed);
	
	// Now generate reproducible random numbers
	for (int i = 0; i < 5; i++) {
		alert("Random " + i, rng.range(1, 100));
	}
}
```
