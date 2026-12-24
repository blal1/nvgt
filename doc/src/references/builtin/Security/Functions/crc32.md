# crc32
Calculate the CRC32 checksum of a string.

`uint crc32(const string&in data);`

## Arguments:
* const string&in data: the data to calculate the checksum for.

## Returns:
uint: the CRC32 checksum of the data, or 0 if the data is empty.

## Remarks:
This is the same CRC32 as in zip files and many other programs. If you store it with some data, you can check later that the data was not damaged by accident, for example because the computer was turned off while a file was being written.

It doesn't protect against people: anyone can modify the data and compute the checksum again, and it is easy to find a different text with the same checksum. To compare files safely, use string_hash_sha256.

## Example:
```NVGT
// Adds the checksum in front of the data, as 4 bytes.
string add_checksum(const string&in data) {
	datastream stream;
	stream.write_uint(crc32(data));
	stream.write(data);
	return stream.str();
}

bool check_data(const string&in stored) {
	if (stored.length() < 4) return false;
	datastream stream(stored);
	uint checksum = stream.read_uint();
	return crc32(stored.substr(4)) == checksum;
}

void main() {
	string stored = add_checksum("level 5, 300 coins");
	alert("The data is", check_data(stored) ? "intact" : "damaged"); // Displays intact.
	stored[10] = "?";
	alert("The data is", check_data(stored) ? "intact" : "damaged"); // Displays damaged.
}
```
