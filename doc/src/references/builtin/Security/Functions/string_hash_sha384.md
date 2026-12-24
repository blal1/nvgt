# string_hash_sha384
Calculate the SHA-384 hash of a string.

`string string_hash_sha384(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash, which can be text or binary data of any length.
* bool binary = false: if true, return the raw bytes of the hash; if false, return them as hexadecimal digits.

## Returns:
string: the SHA-384 hash of the data, which is 48 bytes if binary is true or 96 lowercase hexadecimal digits otherwise.

## Remarks:
SHA-384 is a variant of SHA-512 with a shorter result. It takes the same time to compute. SHA-256 is enough for a game, so use this one if another program or a protocol requires it.

Don't use it alone for passwords, and don't expect it to stop somebody from modifying a file if the hash is stored where they can change it too. The introduction of the Security section explains why.

## Example:
```NVGT
void main() {
	string hash = string_hash_sha384("abc");
	alert("SHA-384 of abc", hash); // Displays cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7
	alert("Length in binary form", string_hash_sha384("abc", true).length() + " bytes"); // Displays 48 bytes.
	alert("With another letter", string_hash_sha384("abd")); // A small change gives a completely different hash.
}
```
