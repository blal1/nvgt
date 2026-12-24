# datastream_byte_order
Specifies the byte order (endianness) for reading and writing binary data in datastreams.

## Values:
* STREAM_BYTE_ORDER_NATIVE: Use the native byte order of the current system. This is the default. It is little-endian on every kind of processor NVGT currently runs on.
* STREAM_BYTE_ORDER_BIG_ENDIAN: Use big-endian byte order (most significant byte first). Also known as network byte order.
* STREAM_BYTE_ORDER_NETWORK: Alias for big-endian. Matches standard network protocols.
* STREAM_BYTE_ORDER_LITTLE_ENDIAN: Use little-endian byte order (least significant byte first). Common on x86/x64 processors.

## Remarks:
Byte order matters when reading or writing multi-byte values (integers larger than 8 bits, floats, doubles) in binary mode. When exchanging data between systems or reading/writing file formats with a specified byte order, you must ensure the stream's byte order matches the expected format.

* Use **NATIVE** for data that only your own game reads.
* Use **BIG_ENDIAN/NETWORK** for network protocols and many file formats (PNG, JPEG, etc.).
* Use **LITTLE_ENDIAN** for formats that specifically require it (WAV files, x86 binary data, etc.).

## Example:
```NVGT
void main() {
	// Create a stream with network byte order for cross-platform compatibility
	datastream ds("", "", STREAM_BYTE_ORDER_NETWORK);
	ds.write_int(0x12345678);
	alert("The bytes in the stream", string_to_hex(ds.str())); // Displays 12345678. With the little-endian order it would be 78563412.
	int value = ds.read_int(); // Read with the same byte order, the number is the one that was written.
	alert("Read back correctly", value == 0x12345678 ? "yes" : "no");
}
```
