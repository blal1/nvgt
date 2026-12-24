# set
Set the calendar to a given local date and time.

`calendar& calendar::set(int year, int month, int day, int hour = 0, int minute = 0, int second = 0, int millisecond = 0, int microsecond = 0);`

## Arguments:
* int year: the year (from -4713 to 9999).
* int month: the month (from 1 to 12).
* int day: the day of the month (from 1 to 31, depending on the month).
* int hour = 0: the hour (from 0 to 23).
* int minute = 0: the minute (from 0 to 59).
* int second = 0: the second (from 0 to 59).
* int millisecond = 0: the millisecond (from 0 to 999).
* int microsecond = 0: the microsecond (from 0 to 999).

## Returns:
calendar&: the calendar itself, so that further calls can be chained.

## Remarks:
This changes only the object, never the clock of the system.

If the date is invalid an exception is thrown, unlike in BGT where this method returned false. Pass the values to `datetime_is_valid()` first if you are not sure about them.

The offset from UTC is chosen for the date you set. A calendar set to a day in summer uses daylight saving time if the timezone has it, even if it is winter now.

## Example:
```NVGT
void main() {
	calendar c;
	c.set(1767, 10, 7, 9);
	alert("Date", c.weekday_name + ", " + c.month_name + " " + c.day + ", " + c.year); // Wednesday, October 7, 1767
}
```
