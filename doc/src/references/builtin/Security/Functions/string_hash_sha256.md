# string_hash_sha256
Calculate the SHA-256 hash of a string.

`string string_hash_sha256(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash.
* bool binary: if true, return the raw binary hash; if false (default), return a hexadecimal string.

## Returns:
string: the SHA-256 hash of the data. The hash is 32 bytes in binary form or 64 hexadecimal characters in string form.

## Remarks:
SHA-256 is part of the SHA-2 family of cryptographic hash functions, producing a 256-bit (32-byte) hash value. It is widely considered secure and is used extensively in security applications, including:
* Digital signatures
* Certificate generation
* Blockchain and cryptocurrency
* Password hashing (when combined with proper salting and stretching)
* Data integrity verification

SHA-256 provides a good balance of security and performance. For applications requiring even higher security margins, consider `string_hash_sha384()` or `string_hash_sha512()`.

A hash is a fixed-size representation of arbitrary data. The same input always produces the same hash, but it is computationally infeasible to find two different inputs that produce the same hash or to reverse the hash to find the original input.

## Example:
```NVGT
void main() {
	string message = "Hello, World!";
	
	// Get hexadecimal hash
	string hex_hash = string_hash_sha256(message);
	alert("SHA-256 (hex)", hex_hash);
	
	// Get binary hash
	string binary_hash = string_hash_sha256(message, true);
	alert("SHA-256 (binary length)", binary_hash.length() + " bytes");
	
	// Demonstrate that identical inputs produce identical hashes
	string same_hash = string_hash_sha256("Hello, World!");
	alert("Hashes match", hex_hash == same_hash ? "yes" : "no");
}
```
