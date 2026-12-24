# adler32
Calculate the Adler-32 checksum of a string.

`uint adler32(const string&in data);`

## Arguments:
* const string&in data: the data to calculate the checksum for.

## Returns:
uint: the Adler-32 checksum of the data, or 0 if the data is empty.

## Remarks:
Adler-32 is the checksum that the zlib format uses. It is simpler than CRC32, and it is weak on short texts, for which many of the possible values never appear. Prefer crc32 unless another program needs this one.

The usual value of Adler-32 for empty data is 1, while this function returns 0. This only matters if you compare the result with another program.

Like crc32, it detects accidental damage only. Anyone can modify the data and compute the checksum again.

## Example:
```NVGT
void main() {
	alert("Adler-32 checksum", adler32("Wikipedia")); // Displays 300286872.
}
```
