# compression_method
Specifies the compression algorithm used by deflating and inflating streams.

## Values:
* COMPRESSION_METHOD_ZLIB: Use the zlib compression format. This is the standard deflate algorithm wrapped with a small header and checksum.
* COMPRESSION_METHOD_GZIP: Use the gzip compression format. This wraps deflate with a gzip header and footer, compatible with the gzip file format.

## Remarks:
Both compression methods use the same underlying DEFLATE algorithm, but they differ in their header and trailer formats:

* **ZLIB** is typically used for general-purpose data compression within applications, network protocols, and file formats that handle their own metadata.
* **GZIP** is compatible with the `.gz` file format and includes filename/timestamp metadata support, making it suitable for file compression.

When compressing data, the sender and receiver must agree on which format to use. GZIP format is required for interoperability with standard gzip utilities and files.

## Example:
```nvgt
void main() {
	// Create a compressed datastream using gzip format
	datastream output;
	output.open();
	
	deflating_writer compressor(output, COMPRESSION_METHOD_GZIP, 9);
	compressor.write("This text will be compressed");
	compressor.close();
	
	// The compressed data is now in 'output'
	string compressed = output.str();
	alert("Compressed", "Size: " + compressed.length() + " bytes");
}
```
