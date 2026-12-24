# get_leap_year
Check whether the year of the datetime is a leap year.

`bool datetime::get_leap_year();`

## Returns:
bool: true if the year has 366 days.

## Remarks:
This is the method behind the `leap_year` property, which is the simpler way to write it. To check a year without creating a datetime, use `datetime_is_leap_year()`.

## Example:
```NVGT
void main() {
	datetime d(2024, 5, 8);
	alert("Is 2024 a leap year?", d.leap_year ? "yes" : "no"); // yes
}
```
