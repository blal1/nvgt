# reset
Set the calendar to the current date and time.

`void calendar::reset();`

## Example:
```NVGT
void main() {
	calendar c(1767, 10, 7, 9);
	alert("Before", c.format(DATE_TIME_FORMAT_SORTABLE));
	c.reset();
	alert("After", c.format(DATE_TIME_FORMAT_SORTABLE));
}
```
