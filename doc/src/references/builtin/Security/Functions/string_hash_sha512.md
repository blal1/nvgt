# string_hash_sha512
Calculate the SHA-512 hash of a string.

`string string_hash_sha512(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash.
* bool binary: if true, return the raw binary hash; if false (default), return a hexadecimal string.

## Returns:
string: the SHA-512 hash of the data. The hash is 64 bytes in binary form or 128 hexadecimal characters in string form.

## Remarks:
SHA-512 produces a 512-bit (64-byte) hash value and is the largest member of the SHA-2 family. It provides the highest security margin of the SHA-2 algorithms and is actually often faster than SHA-256 on 64-bit systems due to its use of 64-bit operations.

SHA-512 is recommended for applications requiring the highest level of hash security, though SHA-256 remains sufficient for most purposes.

The larger hash size means SHA-512 has an even lower probability of hash collisions (two different inputs producing the same hash) compared to smaller hash functions.

## Example:
```NVGT
void main() {
	string message = "Hello, World!";
	
	// Get hexadecimal hash
	string hex_hash = string_hash_sha512(message);
	alert("SHA-512 (hex)", hex_hash);
	
	// Get binary hash
	string binary_hash = string_hash_sha512(message, true);
	alert("SHA-512 (binary length)", binary_hash.length() + " bytes");
}
```
