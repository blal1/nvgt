# random_bytes
Generate a string of cryptographically secure random bytes.

`string random_bytes(uint count);`

## Arguments:
* uint count: the number of random bytes to generate.

## Returns:
string: a string containing the requested number of random bytes, or an empty string on failure.

## Remarks:
This function uses a cryptographically secure random number generator provided by the operating system to generate random bytes suitable for security-sensitive applications such as encryption keys, nonces, and other cryptographic material.

Unlike the pseudorandom generators like `random()` which are fast but predictable if the seed is known, `random_bytes` provides true randomness that cannot be predicted or reproduced, making it appropriate for security purposes.

The returned string contains raw binary data, not printable characters. If you need a human-readable representation, you can convert it using `string_to_hex()` or `string_base64_encode()`.

## Example:
```NVGT
void main() {
	// Generate a 32-byte (256-bit) random key
	string key = random_bytes(32);
	if (key.empty()) {
		alert("Error", "Failed to generate random bytes");
		return;
	}
	alert("Key length", key.length() + " bytes");
	alert("Key (hex)", string_to_hex(key));
}
```
