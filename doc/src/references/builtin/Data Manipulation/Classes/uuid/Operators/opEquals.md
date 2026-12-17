# opEquals
Compare two UUIDs for equality.

`bool uuid::opEquals(const uuid&in other) const;`

## Arguments:
* const uuid&in other: the UUID to compare with.

## Returns:
bool: true if both UUIDs are equal, false otherwise.

## Remarks:
Two UUIDs are considered equal if all 128 bits are identical.

## Example:
```nvgt
void main() {
	uuid a("6ba7b810-9dad-11d1-80b4-00c04fd430c8");
	uuid b("6ba7b810-9dad-11d1-80b4-00c04fd430c8");
	uuid c = uuid_generate();
	alert("Test", a == b ? "Equal" : "Not equal"); // Equal
	alert("Test", a == c ? "Equal" : "Not equal"); // Not equal
}
```
