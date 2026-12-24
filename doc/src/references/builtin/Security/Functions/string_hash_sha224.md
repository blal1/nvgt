# string_hash_sha224
Calculate the SHA-224 hash of a string.

`string string_hash_sha224(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash, which can be text or binary data of any length.
* bool binary = false: if true, return the raw bytes of the hash; if false, return them as hexadecimal digits.

## Returns:
string: the SHA-224 hash of the data, which is 28 bytes if binary is true or 56 lowercase hexadecimal digits otherwise.

## Remarks:
SHA-224 is a variant of SHA-256 with a shorter result. It takes the same time to compute. Use it only when another program or a protocol requires this size.

Don't use it alone for passwords, and don't expect it to stop somebody from modifying a file if the hash is stored where they can change it too. The introduction of the Security section explains why.

## Example:
```NVGT
void main() {
	string hash = string_hash_sha224("abc");
	alert("SHA-224 of abc", hash); // Displays 23097d223405d8228642a477bda255b32aadbce4bda0b3f7e36c9da7
	alert("Length in binary form", string_hash_sha224("abc", true).length() + " bytes"); // Displays 28 bytes.
	alert("With another letter", string_hash_sha224("abd")); // A small change gives a completely different hash.
}
```
