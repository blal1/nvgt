# opAssign
Assign a value to this datetime.

```
datetime& datetime::opAssign(const datetime&in other);
datetime& datetime::opAssign(const timestamp&in value);
datetime& datetime::opAssign(double julian_day);
```

## Arguments:
* const datetime&in other: another datetime to copy.
* const timestamp&in value: a timestamp to convert to a datetime.
* double julian_day: a julian day number.

## Returns:
datetime&: a reference to this datetime after assignment.

## Remarks:
The `=` operator copies the value, so changing one of the two datetimes afterwards doesn't affect the other. This is different from a handle assignment such as `@a = b`, after which both names refer to the same object.

## Example:
```nvgt
void main() {
	datetime first(2024, 5, 8);
	datetime second;
	second = first; // Copy the value
	second.add_days(1);
	alert("first", first.format("%Y-%m-%d")); // Still 2024-05-08
	alert("second", second.format("%Y-%m-%d")); // 2024-05-09
	second = timestamp(0); // Set from a timestamp
	alert("The Unix epoch", second.format("%Y-%m-%d")); // 1970-01-01
}
```
