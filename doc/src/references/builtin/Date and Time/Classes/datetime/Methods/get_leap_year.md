# get_leap_year
Check whether the year of the datetime is a leap year.

`bool datetime::get_leap_year();`

## Returns:
bool: true if the year has 366 days.

## Remarks:
Unlike most other information about a datetime, this must be called as a method. To check a year without creating a datetime, use `datetime_is_leap_year()`.

## Example:
```NVGT
void main() {
	datetime d(2024, 5, 8);
	alert("Is 2024 a leap year?", d.get_leap_year() ? "yes" : "no"); // yes
}
```
