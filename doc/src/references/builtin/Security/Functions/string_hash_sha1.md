# string_hash_sha1
Calculate the SHA-1 hash of a string.

`string string_hash_sha1(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash, which can be text or binary data of any length.
* bool binary = false: if true, return the raw bytes of the hash; if false, return them as hexadecimal digits.

## Returns:
string: the SHA-1 hash of the data, which is 20 bytes if binary is true or 40 lowercase hexadecimal digits otherwise.

## Remarks:
SHA-1 is broken: people have created different files that have the same SHA-1 hash. Only use it when another program or an old protocol requires it, and use string_hash_sha256 for everything else.

## Example:
```NVGT
void main() {
	string hash = string_hash_sha1("abc");
	alert("SHA-1 of abc", hash); // Displays a9993e364706816aba3e25717850c26c9cd0d89d
	alert("Length in binary form", string_hash_sha1("abc", true).length() + " bytes"); // Displays 20 bytes.
	alert("With another letter", string_hash_sha1("abd")); // A small change gives a completely different hash.
}
```
