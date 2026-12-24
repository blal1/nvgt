# skip_eof
Whether to try reading again after the end was reached. Defaults to false.

`bool skip_eof;`

## Remarks:
Normally, once a read went past the end, all the following ones fail until you seek. When this property is true, each read first forgets that the end was reached and tries again.

This is meant for streams that can grow after you reached their end, such as the output of a process, or a datastream that another part of your game writes to. The stdout and stderr streams of the process class have it set to true.

The functions that read an amount or a value honor it. The read_line, read_until and read_7bit_encoded functions don't.

## Example
```NVGT
void main() {
	datastream messages;
	messages.sync_rw_cursors = false; // Don't let write() move the read position.
	messages.skip_eof = true;
	messages.write("first");
	alert("example", messages.read(100)); // Displays "first". The end of the stream was reached.
	messages.write("second"); // More data arrives.
	alert("example", messages.read(100)); // Displays "second".
}
```
