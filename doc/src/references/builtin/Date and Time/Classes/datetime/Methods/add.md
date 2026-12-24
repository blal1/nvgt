# add_days, add_hours, add_minutes, add_months, add_seconds and add_years
Move the datetime forward or backward in time.

1. `bool datetime::add_days(int amount);`
2. `bool datetime::add_hours(int amount);`
3. `bool datetime::add_minutes(int amount);`
4. `bool datetime::add_seconds(int amount);`
5. `bool datetime::add_months(int amount);`
6. `bool datetime::add_years(int amount);`

## Arguments:
* int amount: how many days, hours, minutes, seconds, months or years to add. A negative amount subtracts.

## Returns:
bool: true if the datetime was changed, false if amount is 0.

## Remarks:
The other parts of the date adjust as needed, so adding 7 days to the 28th of December gives the 4th of January of the next year.

Months and years keep the day of the month. If the new month is too short for that day, the last day of the month is used instead: one month after January 31 is February 28, or February 29 in a leap year, and one year after February 29 is February 28.

An exception is thrown if the result falls outside of the years that the class supports.

To add a length of time that consists of several units, use the `+=` operator with a timespan.

## Example:
```NVGT
void main() {
	datetime d(2024, 2, 29);
	d.add_years(1);
	alert("One year after February 29, 2024", d.format("%Y-%m-%d")); // 2025-02-28
	d.add_hours(-1);
	alert("An hour before that", d.format("%Y-%m-%d %H:%M")); // 2025-02-27 23:00
}
```
