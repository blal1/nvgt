# make_UTC
Convert this datetime from local time to UTC.

`void datetime::make_UTC(int timezone_offset);`

## Arguments:
* int timezone_offset: the timezone differential in seconds to adjust by.

## Remarks:
This method adjusts the datetime value from local time to UTC by subtracting the specified timezone offset. Use `TIMEZONE_OFFSET` to get the current system's timezone differential. After calling this method, the datetime will represent the same moment in time but expressed in UTC.

## Example:
```nvgt
void main() {
	datetime dt(2024, 6, 15, 14, 30, 0);
	alert("Local time", dt.format("%Y-%m-%d %H:%M:%S"));
	dt.make_UTC(TIMEZONE_OFFSET);
	alert("UTC time", dt.format("%Y-%m-%d %H:%M:%S"));
}
```
