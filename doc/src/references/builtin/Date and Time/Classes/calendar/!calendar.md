# calendar
A date and time in the system's local timezone, for anything that should match the clock and calendar on the user's desk.

1. `calendar();`
2. `calendar(int year, int month, int day, int hour = 0, int minute = 0, int second = 0, int millisecond = 0, int microsecond = 0);`
3. `calendar(double julian_day);`
4. `calendar(const datetime&in value);`
5. `calendar(const calendar&in other);`

## Arguments (2):
* int year: the year (from -4713 to 9999).
* int month: the month (from 1 to 12).
* int day: the day of the month (from 1 to 31, depending on the month).
* int hour = 0: the hour (from 0 to 23).
* int minute = 0: the minute (from 0 to 59).
* int second = 0: the second (from 0 to 59).
* int millisecond = 0: the millisecond (from 0 to 999).
* int microsecond = 0: the microsecond (from 0 to 999).

## Arguments (3):
* double julian_day: the julian day to convert, in UTC. The result is converted to local time.

## Arguments (4):
* const datetime&in value: the UTC date and time to convert to local time.

## Arguments (5):
* const calendar&in other: the calendar to copy.

## Remarks:
The default constructor sets the calendar to the current date and time. The object does not keep ticking after that, it holds one point in time until you change it. Call `reset()` to bring it up to date.

An impossible date, such as the 30th of February, throws an exception. Use `datetime_is_valid()` first if the numbers come from the user.

The calendar class has nearly everything that the datetime class has, and the two differ only in how they treat timezones:

* A datetime knows nothing about timezones and is normally used for UTC. It is the better choice for storing times, for sending them to other computers and for doing arithmetic.
* A calendar holds local time together with its offset from UTC. It is the better choice for telling the user what time it is, or for asking whether it is evening where they live.

To convert, use `calendar(some_datetime)` in one direction and the `UTC` property in the other. A timestamp can also be assigned to a calendar.

Calendars can be compared with `==`, `!=`, `<`, `<=`, `>` and `>=`. Remember that they are accurate to the microsecond, so two calendars that were filled in from the clock are almost never exactly equal. To find out whether a moment has arrived, check `now >= alarm` rather than `now == alarm`. Older BGT scripts that test for equality need this change, because the calendar in BGT counted in whole seconds.

A timespan can be added to or subtracted from a calendar with the usual operators, and subtracting one calendar from another gives a timespan.

## Properties:
These are all read only. To change a calendar, use `set()`, `reset()`, the add methods or an assignment.

* int year: the year.
* int month: the month, from 1 to 12.
* string month_name: the English name of the month, such as January.
* int day: the day of the month, from 1 to 31.
* int yearday: the day of the year, from 1 to 366.
* int weekday: the day of the week, from 0 for Sunday to 6 for Saturday. In BGT this was 1 for Monday to 7 for Sunday.
* string weekday_name: the English name of the day of the week, such as Monday.
* int hour: the hour, from 0 to 23.
* int hour12: the hour on a 12 hour clock, from 1 to 12. Both midnight and noon are 12.
* bool AM: true before noon.
* bool PM: true from noon onwards.
* int minute: the minute, from 0 to 59.
* int second: the second, from 0 to 59.
* int millisecond: the millisecond, from 0 to 999.
* int microsecond: the microsecond within the millisecond, from 0 to 999.
* bool leap_year: true if the year is a leap year, which has 366 days. To check a year without creating a calendar, use `datetime_is_leap_year()`.
* bool valid: true if the calendar holds a valid date and time. Because invalid dates throw an exception when you try to set them, this is only false in unusual cases. It exists for compatibility with BGT.
* int tzd: the difference between this calendar's local time and UTC in seconds, daylight saving time included. It is positive east of Greenwich, for example 3600 for one hour ahead.
* datetime@ UTC: a new datetime object with the same point in time in UTC.
* timestamp timestamp: the same point in time as a timestamp.
* int64 UTC_time: the same point in time as the number of 100 nanosecond units since midnight UTC on October 15, 1582.
* double julian_day: the local date and time as a julian day. Note that the constructor and the assignment operator expect a julian day in UTC, so use `UTC.julian_day` for a value that can be converted back.

## Example:
```NVGT
void main() {
	calendar now;
	string greeting = "Good evening";
	if (now.hour < 12) greeting = "Good morning";
	else if (now.hour < 18) greeting = "Good afternoon";
	alert(greeting, "It is " + now.weekday_name + ", " + now.month_name + " " + now.day + ", " + now.year + ", " + now.format("%H:%M") + " your time and " + now.UTC.format("%H:%M") + " UTC.");
	// Work out how long it is until midnight.
	calendar midnight(now.year, now.month, now.day);
	midnight.add_days(1);
	timespan left = midnight - now;
	alert("Until midnight", left.hours + " hours and " + left.minutes + " minutes");
}
```
