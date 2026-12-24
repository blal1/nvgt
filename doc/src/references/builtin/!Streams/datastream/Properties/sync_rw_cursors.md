# sync_rw_cursors
Whether the write function also moves the read position. Defaults to true.

`bool sync_rw_cursors;`

## Remarks:
A stream that can both be read and written has two positions. When this property is true, each call to write moves the read position to the place where writing stopped, so you have to seek before you can read what you wrote.

Set it to false to use a datastream as a queue: what is written at one end can then be read from the other, without ever calling seek.

Only write does this. The functions that write a value, such as write_int and write_string, and the `<<` operator never move the read position. Reading never moves the write position.

## Example:
```NVGT
void main() {
	datastream queue;
	queue.sync_rw_cursors = false;
	queue.write("first,");
	queue.write("second,");
	alert("example", queue.read_until(",", false)); // Displays "first,".
	queue.write("third,");
	alert("example", queue.read_until(",", false)); // Displays "second,".
}
```
