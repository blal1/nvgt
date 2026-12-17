# string_hash_sha224
Calculate the SHA-224 hash of a string.

`string string_hash_sha224(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash.
* bool binary: if true, return the raw binary hash; if false (default), return a hexadecimal string.

## Returns:
string: the SHA-224 hash of the data. The hash is 28 bytes in binary form or 56 hexadecimal characters in string form.

## Remarks:
SHA-224 is a truncated version of SHA-256, producing a 224-bit (28-byte) hash value. It provides a good balance between security and hash size when a full 256-bit hash is not needed.

SHA-224 is part of the SHA-2 family of hash functions and is considered cryptographically secure for most applications.

## Example:
```NVGT
void main() {
	string message = "Hello, World!";
	
	// Get hexadecimal hash
	string hex_hash = string_hash_sha224(message);
	alert("SHA-224 (hex)", hex_hash);
	
	// Get binary hash
	string binary_hash = string_hash_sha224(message, true);
	alert("SHA-224 (binary length)", binary_hash.length() + " bytes");
}
```
