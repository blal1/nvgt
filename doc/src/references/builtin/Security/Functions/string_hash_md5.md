# string_hash_md5
Calculate the MD5 hash of a string.

`string string_hash_md5(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash, which can be text or binary data of any length.
* bool binary = false: if true, return the raw bytes of the hash; if false, return them as hexadecimal digits.

## Returns:
string: the MD5 hash of the data, which is 16 bytes if binary is true or 32 lowercase hexadecimal digits otherwise.

## Remarks:
MD5 is broken: it is easy to create two different files that have the same MD5 hash. Only use it when another program or an old file format requires it. For everything else, use string_hash_sha256, or crc32 if you only want to detect accidental damage.

## Example:
```NVGT
void main() {
	string hash = string_hash_md5("abc");
	alert("MD5 of abc", hash); // Displays 900150983cd24fb0d6963f7d28e17f72
	alert("Length in binary form", string_hash_md5("abc", true).length() + " bytes"); // Displays 16 bytes.
	alert("With another letter", string_hash_md5("abd")); // A small change gives a completely different hash.
}
```
