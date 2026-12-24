# flush
Send the data that is waiting in memory to its destination.

`void flush();`

## Remarks:
For speed, what you write to a file may stay in memory for a while before it goes to the disk. This function writes it immediately, so that it isn't lost if the game crashes or if the computer is switched off just after. Closing the stream does this too, so there is no need to call flush just before close.

It is useful for files that stay open for a long time, such as a log. To do it after every write, set the autoflush property to true instead.

It has no effect on a stream that can't be written. Streams that need to know that the data is finished, such as encoders and compressors, still have to be closed to write their last bytes.

## Example:
```NVGT
void main() {
	file log("flush_example.log", "w");
	log.write("The game started.\n");
	log.flush(); // From now on this line is in the file, whatever happens.
	alert("example", file_get_size("flush_example.log")); // Displays 18, the length of the line.
	log.close();
	file_delete("flush_example.log");
}
```
