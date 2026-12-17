# crc32
Calculate the CRC32 checksum of a string.

`uint crc32(const string&in data);`

## Arguments:
* const string&in data: the data to calculate the checksum for.

## Returns:
uint: the CRC32 checksum of the data, or 0 if the data is empty.

## Remarks:
CRC32 (Cyclic Redundancy Check) is a widely-used checksum algorithm that provides good error detection capabilities. It is commonly used for detecting accidental changes to data, such as transmission errors or file corruption.

CRC32 is not suitable for cryptographic purposes or detecting intentional tampering. For security-sensitive applications, use a cryptographic hash function like `string_hash_sha256()` instead.

The checksum is computed over the raw bytes of the input string.

## Example:
```NVGT
void main() {
	string data = "The quick brown fox jumps over the lazy dog";
	uint checksum = crc32(data);
	alert("CRC32 checksum", checksum);
	
	// Store checksum with data for later verification
	string stored_data = data;
	uint stored_checksum = checksum;
	
	// Later, verify the data hasn't changed
	if (crc32(stored_data) == stored_checksum)
		alert("Verification", "Data verified successfully");
}
```
