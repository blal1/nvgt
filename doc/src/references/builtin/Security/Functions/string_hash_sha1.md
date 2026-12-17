# string_hash_sha1
Calculate the SHA-1 hash of a string.

`string string_hash_sha1(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash.
* bool binary: if true, return the raw binary hash; if false (default), return a hexadecimal string.

## Returns:
string: the SHA-1 hash of the data. The hash is 20 bytes in binary form or 40 hexadecimal characters in string form.

## Remarks:
SHA-1 produces a 160-bit (20-byte) hash value. Like MD5, SHA-1 is considered cryptographically weak and should not be used for security-sensitive applications.

SHA-1 is still commonly used for:
* Git commit identifiers
* Legacy system compatibility
* Non-security checksums

For security-sensitive applications, use `string_hash_sha256()` or `string_hash_sha512()` instead.

## Example:
```NVGT
void main() {
	string message = "Hello, World!";
	
	// Get hexadecimal hash
	string hex_hash = string_hash_sha1(message);
	alert("SHA-1 (hex)", hex_hash);
	
	// Get binary hash
	string binary_hash = string_hash_sha1(message, true);
	alert("SHA-1 (binary length)", binary_hash.length() + " bytes");
}
```
