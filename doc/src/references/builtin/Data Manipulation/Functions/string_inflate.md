# string_inflate
Decompress a string that was compressed with the zlib deflate algorithm.

`string string_inflate(const string&in deflated);`

## Arguments:
* const string&in deflated: the compressed data to decompress.

## Returns:
string: the decompressed data, or an empty string if deflated is empty.

## Remarks:
This function decompresses data that was compressed using `string_deflate()` or any other zlib-compatible deflate compressor.

If the data is not valid, an exception is thrown, and `get_last_error()` returns `LAST_ERROR_INVALID_DATA`. If only its end is missing, no error happens and you receive the part that could be decompressed. So for data that comes from a file or from the network, use a try block, and store the original length or a checksum with it if you need to be sure that it is complete.

A few kilobytes of data prepared on purpose can decompress to gigabytes. For data from people you don't trust, use the inflating_reader stream instead, which lets you stop when the result becomes too big.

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

	// Data that was not compressed throws an exception.
	try {
		string_inflate("garbage");
	} catch {
		alert("Error", get_exception_info());
	}
}
```
