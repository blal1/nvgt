# datastream_byte_order
Specifies the byte order (endianness) for reading and writing binary data in datastreams.

## Values:
* STREAM_BYTE_ORDER_NATIVE: Use the native byte order of the current system. This is the default and fastest option when data doesn't need to be portable.
* STREAM_BYTE_ORDER_BIG_ENDIAN: Use big-endian byte order (most significant byte first). Also known as network byte order.
* STREAM_BYTE_ORDER_NETWORK: Alias for big-endian. Matches standard network protocols.
* STREAM_BYTE_ORDER_LITTLE_ENDIAN: Use little-endian byte order (least significant byte first). Common on x86/x64 processors.

## Remarks:
Byte order matters when reading or writing multi-byte values (integers larger than 8 bits, floats, doubles) in binary mode. When exchanging data between systems or reading/writing file formats with a specified byte order, you must ensure the stream's byte order matches the expected format.

* Use **NATIVE** when data stays on the same machine or you're working with native binary formats.
* Use **BIG_ENDIAN/NETWORK** for network protocols and many file formats (PNG, JPEG, etc.).
* Use **LITTLE_ENDIAN** for formats that specifically require it (WAV files, x86 binary data, etc.).

## Example:
```nvgt
void main() {
	// Create a stream with network byte order for cross-platform compatibility
	datastream ds("", "", STREAM_BYTE_ORDER_NETWORK);
	
	// Write an integer - will be stored in big-endian format
	ds.write_int(0x12345678);
	
	// Read it back
	ds.seek(0);
	int value = ds.read_int();
	
	alert("Value", "0x" + string_to_hex(value));
}
```
