# adler32
Calculate the Adler-32 checksum of a string.

`uint adler32(const string&in data);`

## Arguments:
* const string&in data: the data to calculate the checksum for.

## Returns:
uint: the Adler-32 checksum of the data, or 0 if the data is empty.

## Remarks:
Adler-32 is a checksum algorithm that is faster to compute than CRC32, though with slightly weaker error detection properties. It was designed by Mark Adler and is used in the zlib compression library.

Adler-32 is useful for quick integrity checks where speed is more important than the strongest possible error detection. For more robust error detection, consider using `crc32()` instead.

The checksum is computed over the raw bytes of the input string, so it works equally well with text or binary data.

## Example:
```NVGT
void main() {
	string data = "Hello, World!";
	uint checksum = adler32(data);
	alert("Adler-32 checksum", checksum);
	
	// Verify data integrity
	string received_data = "Hello, World!";
	if (adler32(received_data) == checksum)
		alert("Integrity", "Data is intact");
	else
		alert("Integrity", "Data has been corrupted");
}
```
