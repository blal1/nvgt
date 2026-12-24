# opSub
Subtract a time value from a timestamp or find the difference between timestamps.

```
timestamp timestamp::opSub(int64 microseconds) const;
timestamp timestamp::opSub(const timespan&in value) const;
int64 timestamp::opSub(const timestamp&in other) const;
```

## Arguments:
* int64 microseconds: the number of microseconds to subtract.
* const timespan&in value: a timespan to subtract.
* const timestamp&in other: another timestamp to find the difference from.

## Returns:
* timestamp: a new timestamp when subtracting microseconds or a timespan.
* int64: the difference in microseconds when subtracting another timestamp.

## Remarks:
This operator has two uses: subtracting time from a timestamp to get an earlier timestamp, or subtracting one timestamp from another to get the difference in microseconds.

## Example:
```nvgt
void main() {
	timestamp ts1;
	timestamp earlier = ts1 - 5000000; // 5 seconds earlier
	alert("Earlier", earlier.format("%H:%M:%S"));
	
	wait(1000);
	timestamp ts2;
	int64 diff = ts2 - ts1;
	alert("Difference", diff + " microseconds (about " + (diff / 1000) + " ms)");
}
```
