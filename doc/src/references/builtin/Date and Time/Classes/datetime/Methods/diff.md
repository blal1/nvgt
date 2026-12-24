# diff_days, diff_hours, diff_minutes, diff_months, diff_seconds and diff_years
Get the length of time between this datetime and another one, measured in one unit.

1. `int64 datetime::diff_days(const datetime&in other);`
2. `int64 datetime::diff_hours(const datetime&in other);`
3. `int64 datetime::diff_minutes(const datetime&in other);`
4. `int64 datetime::diff_seconds(const datetime&in other);`
5. `int64 datetime::diff_months(const datetime&in other);`
6. `double datetime::diff_years(const datetime&in other);`

## Arguments:
* const datetime&in other: the datetime to compare with.

## Returns:
* int64 (1 to 5): the number of complete units between the two datetimes.
* double (6): the number of years, including the fraction of the last one.

## Remarks:
The result is never negative, no matter which of the two datetimes is earlier.

Every method except `diff_years()` ignores an incomplete unit. A month is complete once the same day of the month and time of day have been reached, so from January 31 to February 29 is 0 months.

To split a difference into several parts, such as days and hours, subtract the datetimes instead and use the properties of the resulting timespan.

## Example:
```NVGT
void main() {
	datetime a(2024, 1, 1);
	datetime b(2025, 7, 2, 12);
	alert("Days", a.diff_days(b)); // 548
	alert("Hours", a.diff_hours(b)); // 13164
	alert("Months", b.diff_months(a)); // 18
	alert("Years", a.diff_years(b)); // 1.5
}
```
