# opEquals
Check if two timestamps are equal.

`bool timestamp::opEquals(const timestamp&in other) const;`

## Arguments:
* const timestamp&in other: the timestamp to compare against.

## Returns:
bool: true if both timestamps represent the same point in time, false otherwise.

## Remarks:
This operator enables the == and != operators for timestamps. Two timestamps are equal if they represent exactly the same microsecond value.

## Example:
```nvgt
void main() {
	timestamp ts1;
	timestamp ts2 = ts1;
	timestamp ts3;
	
	if (ts1 == ts2) alert("Equal", "ts1 and ts2 are equal");
	if (ts1 != ts3) alert("Not equal", "ts1 and ts3 are different");
}
```
