# compression_method
Specifies the compression algorithm used by deflating and inflating streams.

## Values:
* COMPRESSION_METHOD_ZLIB: Use the zlib compression format. This is the standard deflate algorithm wrapped with a small header and checksum.
* COMPRESSION_METHOD_GZIP: Use the gzip compression format. This wraps deflate with a gzip header and footer, compatible with the gzip file format.

## Remarks:
Both compression methods use the same underlying DEFLATE algorithm, but they differ in their header and trailer formats:

* **ZLIB** is typically used for general-purpose data compression within applications, network protocols, and file formats that handle their own metadata.
* **GZIP** is the format of `.gz` files. Its header has room for a file name and a date, though NVGT does not fill them in.

When compressing data, the sender and receiver must agree on which format to use. Use the gzip format to exchange files with the gzip program and similar tools. The string_deflate and string_inflate functions use the zlib format.

## Example:
```NVGT
void main() {
	// Create a compressed datastream using gzip format
	datastream output;
	deflating_writer compressor(output, COMPRESSION_METHOD_GZIP, 9);
	compressor.write("ha, ha, ha, ha, ha, ha, ha, ha, ha, ha, ha");
	compressor.close();
	
	// The compressed data is now in the output stream. It is only complete because the compressor was closed.
	string compressed = output.str();
	alert("Compressed", "42 characters became " + compressed.length() + " bytes");
}
```
