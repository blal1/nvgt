# string_hash_sha512
Calculate the SHA-512 hash of a string.

`string string_hash_sha512(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash, which can be text or binary data of any length.
* bool binary = false: if true, return the raw bytes of the hash; if false, return them as hexadecimal digits.

## Returns:
string: the SHA-512 hash of the data, which is 64 bytes if binary is true or 128 lowercase hexadecimal digits otherwise.

## Remarks:
SHA-512 belongs to the same family as SHA-256, and gives a longer result. SHA-256 is enough for a game, so use this one if another program or a protocol requires it.

Don't use it alone for passwords, and don't expect it to stop somebody from modifying a file if the hash is stored where they can change it too. The introduction of the Security section explains why.

## Example:
```NVGT
void main() {
	string hash = string_hash_sha512("abc");
	alert("SHA-512 of abc", hash); // Displays ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f
	alert("Length in binary form", string_hash_sha512("abc", true).length() + " bytes"); // Displays 64 bytes.
	alert("With another letter", string_hash_sha512("abd")); // A small change gives a completely different hash.
}
```
