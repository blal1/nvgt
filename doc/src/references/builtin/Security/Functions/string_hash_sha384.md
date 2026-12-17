# string_hash_sha384
Calculate the SHA-384 hash of a string.

`string string_hash_sha384(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash.
* bool binary: if true, return the raw binary hash; if false (default), return a hexadecimal string.

## Returns:
string: the SHA-384 hash of the data. The hash is 48 bytes in binary form or 96 hexadecimal characters in string form.

## Remarks:
SHA-384 is a truncated version of SHA-512, producing a 384-bit (48-byte) hash value. It offers higher security than SHA-256 while being slightly faster than SHA-512 due to the truncation.

SHA-384 is part of the SHA-2 family and is recommended when a 256-bit hash is insufficient but a full 512-bit hash is not required.

## Example:
```NVGT
void main() {
	string message = "Hello, World!";
	
	// Get hexadecimal hash
	string hex_hash = string_hash_sha384(message);
	alert("SHA-384 (hex)", hex_hash);
	
	// Get binary hash
	string binary_hash = string_hash_sha384(message, true);
	alert("SHA-384 (binary length)", binary_hash.length() + " bytes");
}
```
