# opCmp
Compare two UUIDs for ordering.

`int uuid::opCmp(const uuid&in other);`

## Arguments:
* const uuid&in other: the UUID to compare with.

## Returns:
int: -1 if this UUID is less than other, 1 if greater, 0 if equal.

## Remarks:
This operator enables comparison operators (<, >, <=, >=) between UUIDs. UUIDs are compared byte by byte, which is useful for sorting but does not necessarily correspond to any temporal ordering (except for time-based UUID versions).

## Example:
```nvgt
void main() {
	uuid a = uuid_generate();
	uuid b = uuid_generate();
	if (a < b)
		alert("Compare", "a is less than b");
	else if (a > b)
		alert("Compare", "a is greater than b");
	else
		alert("Compare", "a equals b");
}
```
