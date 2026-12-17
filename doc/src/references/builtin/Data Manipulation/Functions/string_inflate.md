# string_inflate
Decompress a string that was compressed with the zlib deflate algorithm.

`string string_inflate(const string&in deflated);`

## Arguments:
* const string&in deflated: the compressed data to decompress.

## Returns:
string: the decompressed data, or an empty string on error.

## Remarks:
This function decompresses data that was compressed using `string_deflate()` or any other zlib-compatible deflate compressor.

If the input data is not valid deflate-compressed data, the function may return an empty string or incomplete data.

## Example:
```NVGT
void main() {
	string original = "Hello, World! This message will be compressed and decompressed.";
	
	// Compress
	string compressed = string_deflate(original);
	alert("Compressed size", compressed.length() + " bytes");
	
	// Decompress
	string restored = string_inflate(compressed);
	alert("Restored", restored);
	alert("Match", original == restored ? "yes" : "no");
}
```
