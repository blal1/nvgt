# timestamp
Stores a unix timestamp with microsecond accuracy and provides methods for comparing them.

1. `timestamp();`
2. `timestamp(int64 microseconds);`
3. `timestamp(const timestamp&in other);`

## Arguments:
* int64 microseconds (2): the initial value of the timestamp, in microseconds since the unix epoch.
* const timestamp&in other (3): the timestamp to copy.

## Remarks:
If a timestamp object is initialized with the default constructor, it will be set to the system's current date and time.
The unix epoch began on January 1st, 1970 at 12 AM UTC.

A timestamp is a plain value like an integer rather than a handle, and converts to an int64 on its own where one is expected. It is the simplest of the date and time classes: use it to store a point in time in a file or to find out how long ago something happened, and convert it to a datetime or calendar when you need to know its year, month or hour.

To measure time while a game runs, use a timer instead. A timestamp follows the system clock, which the user can change.

## Example:
```NVGT
void main() {
	timestamp start;
	alert("Example", "Close this message when you like.");
	timestamp finish;
	alert("Example", "That took " + ((finish - start) / MILLISECONDS) + " milliseconds.");
	alert("Seconds since the Unix epoch", finish / SECONDS);
	datetime d(finish);
	alert("The year in UTC", d.year);
}
```
