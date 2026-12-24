# string_hash_sha256
Calculate the SHA-256 hash of a string.

`string string_hash_sha256(const string&in data, bool binary = false);`

## Arguments:
* const string&in data: the data to hash, which can be text or binary data of any length.
* bool binary = false: if true, return the raw bytes of the hash; if false, return them as hexadecimal digits.

## Returns:
string: the SHA-256 hash of the data, which is 32 bytes if binary is true or 64 lowercase hexadecimal digits otherwise.

## Remarks:
The same data always gives the same hash, two different texts with the same hash have never been found, and the data can't be computed from its hash, except by trying all the likely texts. It is the one to choose when you have no particular reason to use another.

In a game, it can be used to check that a downloaded file is the one you published, by comparing its hash with one that you put in the game or that comes from a server that you trust. It can also tell quickly whether two big files are the same.

Don't use it alone for passwords, and don't expect it to stop somebody from modifying a file if the hash is stored where they can change it too. The introduction of the Security section explains why.

## Example:
```NVGT
void main() {
	string hash = string_hash_sha256("abc");
	alert("SHA-256 of abc", hash); // Displays ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
	alert("Length in binary form", string_hash_sha256("abc", true).length() + " bytes"); // Displays 32 bytes.
	alert("With another letter", string_hash_sha256("abd")); // A small change gives a completely different hash.
}
```
