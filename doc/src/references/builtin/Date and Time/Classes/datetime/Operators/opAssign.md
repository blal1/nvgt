# opAssign
Assign a value to this datetime.

```
datetime& datetime::opAssign(const datetime&in other);
datetime& datetime::opAssign(const timestamp&in value);
datetime& datetime::opAssign(double julian_day);
```

## Arguments:
* const datetime&in other: another datetime to copy.
* const timestamp&in value: a timestamp to convert to datetime.
* double julian_day: a Julian day number.

## Returns:
datetime&: a reference to this datetime after assignment.

## Remarks:
This operator allows assigning a new value to an existing datetime using the = operator. You can copy from another datetime, convert from a timestamp, or set it from a Julian day number.

## Example:
```nvgt
void main() {
	datetime@ dt1 = datetime();
	datetime@ dt2 = datetime();
	@dt2 = dt1; // Copy dt1 to dt2
	
	timestamp ts;
	datetime@ dt3 = datetime();
	@dt3 = ts; // Set from timestamp
	
	alert("dt2", dt2.format("%Y-%m-%d"));
	alert("dt3", dt3.format("%Y-%m-%d"));
}
```
