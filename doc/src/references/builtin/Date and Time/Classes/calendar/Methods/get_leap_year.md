# get_leap_year
Check whether the year of the calendar is a leap year.

`bool calendar::get_leap_year();`

## Returns:
bool: true if the year has 366 days.

## Remarks:
This is the method behind the `leap_year` property, which is the simpler way to write it and works as it did in BGT.

To check a year without creating a calendar, use `datetime_is_leap_year()`.

## Example:
```NVGT
void main() {
	calendar c;
	alert(c.year, c.leap_year ? "This is a leap year." : "This is not a leap year.");
}
```
