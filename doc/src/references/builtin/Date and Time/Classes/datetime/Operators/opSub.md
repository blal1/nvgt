# opSub
Subtract a length of time from this datetime, or find the length of time between two datetimes.

1. `datetime@ datetime::opSub(const timespan&in value) const;`
2. `timespan datetime::opSub(const datetime&in other) const;`

## Arguments (1):
* const timespan&in value: the length of time to subtract.

## Arguments (2):
* const datetime&in other: the datetime to subtract from this one.

## Returns:
* datetime@ (1): a new datetime, leaving this one unchanged.
* timespan (2): the difference, which is negative if this datetime is the earlier one.

## Example:
```NVGT
void main() {
	datetime a(2024, 5, 8);
	datetime b(2024, 5, 10, 6);
	timespan difference = b - a;
	alert("Difference", difference.days + " days and " + difference.hours + " hours"); // 2 days and 6 hours
	datetime yesterday = a - timespan(1, 0, 0, 0, 0);
	alert("The day before", yesterday.format("%Y-%m-%d")); // 2024-05-07
}
```
