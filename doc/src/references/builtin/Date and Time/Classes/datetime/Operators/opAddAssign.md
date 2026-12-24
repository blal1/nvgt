# opAddAssign
Move this datetime forward by the length of a timespan.

`datetime& datetime::opAddAssign(const timespan&in value);`

## Arguments:
* const timespan&in value: the length of time to add.

## Returns:
datetime&: a reference to this datetime.

## Example:
```NVGT
void main() {
	datetime d(2024, 5, 8, 12);
	d += 45 * MINUTES; // A number of microseconds converts to a timespan.
	alert("45 minutes after noon", d.format("%H:%M")); // 12:45
}
```
