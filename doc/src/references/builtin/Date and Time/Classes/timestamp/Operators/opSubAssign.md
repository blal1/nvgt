# opSubAssign
Subtract a time value from this timestamp in place.

```
timestamp& timestamp::opSubAssign(int64 microseconds);
timestamp& timestamp::opSubAssign(const timespan&in value);
```

## Arguments:
* int64 microseconds: the number of microseconds to subtract.
* const timespan&in value: a timespan to subtract.

## Returns:
timestamp&: a reference to this timestamp after modification.

## Remarks:
This operator modifies the timestamp in place, subtracting the specified time value using the -= operator.

## Example:
```nvgt
void main() {
	timestamp ts;
	alert("Before", ts.format("%H:%M:%S"));
	ts -= 30000000; // Subtract 30 seconds
	alert("After -30s", ts.format("%H:%M:%S"));
	
	timespan one_hour(0, 1, 0, 0, 0);
	ts -= one_hour;
	alert("After -1hr", ts.format("%H:%M:%S"));
}
```
