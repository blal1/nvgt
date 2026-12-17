# opAssign
Assign a value to this timestamp.

```
timestamp& timestamp::opAssign(const timestamp&in other);
timestamp& timestamp::opAssign(int64 microseconds);
```

## Arguments:
* const timestamp&in other: another timestamp to copy.
* int64 microseconds: a raw microsecond value representing the time since the Unix epoch.

## Returns:
timestamp&: a reference to this timestamp after assignment.

## Remarks:
This operator allows assigning a new value to an existing timestamp using the = operator. You can either copy from another timestamp or set it directly from a microsecond value.

## Example:
```nvgt
void main() {
	timestamp ts1;
	timestamp ts2;
	ts2 = ts1; // Copy ts1 to ts2
	
	timestamp ts3;
	ts3 = 0; // Set to Unix epoch (January 1, 1970)
	alert("Epoch", ts3.format(DATE_TIME_FORMAT_ISO8601));
}
```
