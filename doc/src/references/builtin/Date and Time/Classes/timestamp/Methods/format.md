# format
Format the timestamp as a human-readable string.

`string timestamp::format(const string&in fmt, int tzd = 0xffff);`

## Arguments:
* const string&in fmt: the format string specifying how to format the date/time.
* int tzd = 0xffff: the timezone offset in seconds that `%z` and `%Z` write into the string (defaults to UTC). It does not change the time itself, which is always given in UTC. Assign the timestamp to a calendar to show local time.

## Returns:
string: the formatted date/time string.

## Remarks:
This method formats the timestamp according to the provided format string. These are the most common format specifiers, see `datetime::format()` for all of them:
* %Y - 4-digit year
* %m - 2-digit month (01-12)
* %d - 2-digit day (01-31)
* %H - 2-digit hour in 24-hour format (00-23)
* %M - 2-digit minute (00-59)
* %S - 2-digit second (00-59)
* %i - 3-digit millisecond (000-999)
* %z - timezone offset

You can also use predefined format constants like `DATE_TIME_FORMAT_ISO8601`.

## Example:
```nvgt
void main() {
	timestamp ts;
	alert("ISO8601", ts.format(DATE_TIME_FORMAT_ISO8601));
	alert("Custom", ts.format("%Y-%m-%d %H:%M:%S"));
	alert("Date only", ts.format("%d/%m/%Y"));
}
```
