# Operators
The calendar class supports assignment, comparison and arithmetic.

1. `calendar& opAssign(const calendar&in other);`
2. `calendar& opAssign(const timestamp&in value);`
3. `calendar& opAssign(double julian_day);`
4. `bool opEquals(const calendar&in other) const;`
5. `int opCmp(const calendar&in other) const;`
6. `calendar@ opAdd(const timespan&in value) const;`
7. `calendar@ opSub(const timespan&in value) const;`
8. `timespan opSub(const calendar&in other) const;`
9. `calendar& opAddAssign(const timespan&in value);`
10. `calendar& opSubAssign(const timespan&in value);`

## Arguments:
* const calendar&in other (1, 4, 5, 8): the calendar to copy, compare with or subtract.
* const timestamp&in value (2): the point in time to copy.
* double julian_day (3): the julian day to copy.
* const timespan&in value (6, 7, 9, 10): the length of time to add or subtract.

## Remarks:
Assigning with `=` copies the value (1 to 3). A timestamp and a julian day are taken as UTC and converted to local time.

The comparison operators (4 and 5) compare points in time, accurate to the microsecond.

The operators `+` and `-` with a timespan (6 and 7) return a new calendar and leave the original alone, while `+=` and `-=` (9 and 10) change the calendar itself. Subtracting a calendar from another (8) gives a timespan, which is negative if the first calendar is the earlier one.

## Example:
```NVGT
void main() {
	calendar start(2024, 3, 1, 20);
	calendar finish = start + timespan(0, 1, 30, 0, 0); // An hour and a half later
	alert("The match ends at", finish.format("%H:%M")); // 21:30
	timespan length = finish - start;
	alert("Length", length.total_minutes + " minutes"); // 90 minutes
	alert("Order", start < finish ? "It starts before it ends." : "Something is wrong.");
}
```
