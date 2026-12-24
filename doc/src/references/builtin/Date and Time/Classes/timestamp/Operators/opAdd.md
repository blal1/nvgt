# opAdd
Add a time value to a timestamp.

```
timestamp timestamp::opAdd(int64 microseconds) const;
timestamp timestamp::opAdd(const timespan&in value) const;
```

## Arguments:
* int64 microseconds: the number of microseconds to add.
* const timespan&in value: a timespan to add.

## Returns:
timestamp: a new timestamp representing the result of the addition.

## Remarks:
This operator allows adding time to a timestamp using the + operator. You can add either a raw number of microseconds or a timespan object. The original timestamp is not modified; a new timestamp is returned.

## Example:
```nvgt
void main() {
	timestamp ts;
	timestamp later = ts + 5000000; // Add 5 seconds (in microseconds)
	alert("Original", ts.format("%H:%M:%S"));
	alert("5 seconds later", later.format("%H:%M:%S"));
	
	timespan one_hour(0, 1, 0, 0, 0); // 1 hour
	timestamp much_later = ts + one_hour;
	alert("1 hour later", much_later.format("%H:%M:%S"));
}
```
