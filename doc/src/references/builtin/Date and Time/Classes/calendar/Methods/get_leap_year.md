# get_leap_year
Check whether the year of the calendar is a leap year.

`bool calendar::get_leap_year();`

## Returns:
bool: true if the year has 366 days.

## Remarks:
This was the property `leap_year` in BGT. In NVGT it must currently be called as a method.

To check a year without creating a calendar, use `datetime_is_leap_year()`.

## Example:
```NVGT
void main() {
	calendar c;
	alert(c.year, c.get_leap_year() ? "This is a leap year." : "This is not a leap year.");
}
```
