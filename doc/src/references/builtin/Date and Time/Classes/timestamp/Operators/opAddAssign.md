# opAddAssign
Add a time value to this timestamp in place.

```
timestamp& timestamp::opAddAssign(int64 microseconds);
timestamp& timestamp::opAddAssign(const timespan&in value);
```

## Arguments:
* int64 microseconds: the number of microseconds to add.
* const timespan&in value: a timespan to add.

## Returns:
timestamp&: a reference to this timestamp after modification.

## Remarks:
This operator modifies the timestamp in place, adding the specified time value using the += operator.

## Example:
```nvgt
void main() {
	timestamp ts;
	alert("Before", ts.format("%H:%M:%S"));
	ts += 10000000; // Add 10 seconds
	alert("After +10s", ts.format("%H:%M:%S"));
	
	timespan five_min(0, 0, 5, 0, 0);
	ts += five_min;
	alert("After +5min", ts.format("%H:%M:%S"));
}
```
