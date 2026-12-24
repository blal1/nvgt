# random_bytes
Generate a string of random bytes that can't be predicted.

`string random_bytes(uint count);`

## Arguments:
* uint count: the number of random bytes to generate.

## Returns:
string: the random bytes, or an empty string if count is 0 or if the operating system could not provide them.

## Remarks:
The bytes come from the secure random generator of the operating system. Use this function for keys, for codes sent to a player and for anything else that nobody should be able to guess. The random function and the random generator classes are not suitable for that, since their next numbers can be computed from the previous ones, but they are what you need for gameplay.

The result is binary data. To display it or to put it in a text file, use string_to_hex or string_base64_encode.

32 bytes are a good size for a key.

## Example:
```NVGT
void main() {
	string key = random_bytes(32);
	if (key.empty()) {
		alert("Error", "Could not generate random bytes.");
		return;
	}
	alert("A new key", string_to_hex(key)); // Displays 64 hexadecimal digits.
	alert("A code to read aloud", string_base32_encode(random_bytes(5))); // Displays 8 letters and digits.
}
```
