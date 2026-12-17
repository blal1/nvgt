# string_hash_md5
Calculate the MD5 hash of a string.

`string string_hash_md5(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash.
* bool binary: if true, return the raw binary hash; if false (default), return a hexadecimal string.

## Returns:
string: the MD5 hash of the data. The hash is 16 bytes in binary form or 32 hexadecimal characters in string form.

## Remarks:
MD5 produces a 128-bit (16-byte) hash value. While MD5 is fast and widely supported, it is considered cryptographically broken and should not be used for security purposes such as password hashing or digital signatures.

MD5 remains useful for non-security purposes such as:
* Verifying file integrity against accidental corruption
* Creating checksums for cache invalidation
* Generating unique identifiers from content

For security-sensitive applications, use `string_hash_sha256()` or stronger hash functions instead.

## Example:
```NVGT
void main() {
	string message = "Hello, World!";
	
	// Get hexadecimal hash
	string hex_hash = string_hash_md5(message);
	alert("MD5 (hex)", hex_hash);
	
	// Get binary hash
	string binary_hash = string_hash_md5(message, true);
	alert("MD5 (binary length)", binary_hash.length() + " bytes");
}
```
