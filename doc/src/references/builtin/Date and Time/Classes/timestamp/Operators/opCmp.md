# opCmp
Compare two timestamps.

`int timestamp::opCmp(const timestamp&in other) const;`

## Arguments:
* const timestamp&in other: the timestamp to compare against.

## Returns:
int: -1 if this timestamp is earlier than other, 0 if equal, 1 if this timestamp is later.

## Remarks:
This operator enables comparison operators (<, <=, >, >=) between timestamps. It compares the underlying microsecond values.

## Example:
```nvgt
void main() {
	timestamp ts1;
	wait(100);
	timestamp ts2;
	
	if (ts1 < ts2) alert("Result", "ts1 is earlier than ts2");
	if (ts2 > ts1) alert("Result", "ts2 is later than ts1");
	
	timestamp ts3 = ts1;
	if (ts1 <= ts3) alert("Result", "ts1 is equal to ts3");
}
```
