# string_deflate
Compress a string using the zlib deflate algorithm.

`string string_deflate(const string&in data, int compression_level = 9);`

## Arguments:
* const string&in data: the data to compress.
* int compression_level = 9: the compression level from 0 (no compression) to 9 (maximum compression), or -1 for the default level of zlib, a compromise between size and speed.

## Returns:
string: the compressed data, or an empty string if data is empty.

## Remarks:
This function uses the zlib DEFLATE compression algorithm to reduce the size of the input data. The compressed output can be decompressed using `string_inflate()`.

Higher compression levels produce smaller output but take longer to compress. Level 1 is fastest with less compression, level 9 is slowest with best compression, and level 0 performs no compression at all (the result is then slightly longer than the data). An exception is thrown for any other level.

The compressed data is binary and may contain any byte values, so it should be encoded (e.g., with base64) before transmission over text-only protocols.

Very short strings can become longer. To compress data that is too big to hold in memory, or to use the gzip format, see the deflating_writer stream.

## Example:
```NVGT
void main() {
	string original = "This is some text that will be compressed. ";
	// Repeat to make compression more effective
	for (int i = 0; i < 10; i++) original += original;

	string compressed = string_deflate(original);

	alert("Original size", original.length() + " bytes");
	alert("Compressed size", compressed.length() + " bytes");

	// Decompress and verify
	string decompressed = string_inflate(compressed);
	alert("Decompressed matches original", original == decompressed ? "yes" : "no");
}
```
