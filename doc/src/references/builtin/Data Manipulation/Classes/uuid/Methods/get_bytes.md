# get_bytes
Get the 16 bytes of the UUID.

`string uuid::get_bytes() const;`

## Returns:
string: the UUID as 16 bytes, in network byte order.

## Remarks:
This is a compact form for storing or sending a UUID, which set_bytes() turns back into one.

## Example:
```NVGT
void main() {
	uuid id = uuid_generate_random();
	string bytes = id.get_bytes(); // Less than half as long as the text, for files and network messages.
	uuid copy;
	copy.set_bytes(bytes);
	alert("UUID", bytes.length() + " bytes instead of " + id.str.length() + ", equal: " + (copy == id)); // 16 bytes instead of 36, equal: true
}
```
