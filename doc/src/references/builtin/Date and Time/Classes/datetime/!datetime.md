# datetime
A date and time made up of years, months, days, hours, minutes, seconds, milliseconds and microseconds, without any timezone.

1. `datetime();`
2. `datetime(double julian_day);`
3. `datetime(int year, int month, int day, int hour = 0, int minute = 0, int second = 0, int millisecond = 0, int microsecond = 0);`
4. `datetime(const timestamp&in timestamp);`
5. `datetime(const datetime&in other);`

## Arguments (2):
* double julian_day: the julian day to set the time based on.

## Arguments (3):
* int year: the year to set (from -4713 to 9999).
* int month: the month to set (from 1 to 12).
* int day: the day to set (from 1 to 31, depending on the month).
* int hour = 0: the hour to set (from 0 to 23).
* int minute = 0: the minute to set (from 0 to 59).
* int second = 0: the second to set (from 0 to 59).
* int millisecond = 0: the millisecond to set (from 0 to 999).
* int microsecond = 0: the microsecond to set (from 0 to 999).

## Arguments (4):
* const timestamp&in timestamp: the point in time to convert.

## Arguments (5):
* const datetime&in other: the datetime to copy.

## Remarks:
The default constructor sets the object to the current date and time in UTC, not in the user's own timezone. Use the calendar class to get or show local time. As a datetime does not deal with timezones and daylight saving time, it is the better of the two for storing dates and for calculations.

The object does not follow the clock. It keeps the time it was given until you change it, for example with `reset()`.

An impossible date throws an exception. Use `datetime_is_valid()` first if you don't know whether the values are correct.

Datetimes can be compared with each other. A timespan can be added to or subtracted from a datetime, and subtracting one datetime from another gives a timespan.

## Example:
```NVGT
void main() {
	datetime now;
	alert("UTC time", now.weekday_name + ", " + now.format("%Y-%m-%d %H:%M"));
	datetime release(2012, 12, 21, 18, 30);
	timespan since = now - release;
	alert("Since the release", since.days + " days and " + since.hours + " hours");
	datetime tomorrow = now + timespan(1, 0, 0, 0, 0);
	alert("Tomorrow", tomorrow.format("%B %e"));
}
```
