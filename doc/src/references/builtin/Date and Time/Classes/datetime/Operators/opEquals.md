# opEquals
Check whether this datetime is equal to another one, using the `==` or `!=` operator.

`bool datetime::opEquals(const datetime&in other) const;`

## Arguments:
* const datetime&in other: the datetime to compare with.

## Returns:
bool: true if both hold the same date and time.

## Remarks:
Everything down to the microsecond must match. To check whether two datetimes fall on the same day, compare their year and yearday properties instead.
