# diff_days, diff_hours, diff_minutes, diff_months, diff_seconds and diff_years
Get the length of time between this calendar and another one, measured in one unit.

1. `int64 calendar::diff_days(const calendar&in other);`
2. `int64 calendar::diff_hours(const calendar&in other);`
3. `int64 calendar::diff_minutes(const calendar&in other);`
4. `int64 calendar::diff_seconds(const calendar&in other);`
5. `int64 calendar::diff_months(const calendar&in other);`
6. `double calendar::diff_years(const calendar&in other);`

## Arguments:
* const calendar&in other: the calendar to compare with.

## Returns:
* int64 (1 to 5): the number of complete units between the two calendars.
* double (6): the number of years, including the fraction of the last one.

## Remarks:
The result is never negative, no matter which of the two calendars is earlier. Compare them with `<` or `>` if you need to know that.

Every method except `diff_years()` ignores an incomplete unit, so two moments that are 47 hours apart are 1 day apart. A month is complete once the same day of the month and time of day have been reached. From January 31 to February 29 is therefore 0 months.

To split a difference into several parts, such as days and hours, subtract the calendars instead and use the properties of the resulting timespan.

## Example:
```NVGT
void main() {
	calendar born(1990, 5, 17);
	calendar today(2024, 5, 16);
	alert("Age", int(born.diff_years(today)) + " years"); // 33 years, as the birthday is tomorrow.
	alert("In other units", born.diff_months(today) + " months or " + born.diff_days(today) + " days");
}
```
