# duplicating_writer
Writes everything it receives to several streams.

1. `duplicating_writer(const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`
2. `duplicating_writer(datastream@ stream, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments:
* datastream@ stream (2): the stream to connect to, which must be one that can be written.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Methods:
* `duplicating_writer@ add(datastream@ stream);`: add a stream that will also receive the data. The return value is this stream, so that calls can be chained. An exception is thrown if the stream you add can't be written.
* `duplicating_writer@ opAdd(datastream@ stream);`: the `+` operator, which does the same thing as add.
* `duplicating_writer@ opAddAssign(datastream@ stream);`: the `+=` operator, which does the same thing too.

## Remarks:
This stream can only be written. It has all the functions of the datastream class, which documents them, but it has no position, so seeking doesn't work and `write()` returns 0 even when it succeeds. Check the good property instead.

A stream created without arguments has to be opened with its open function, which takes the same arguments as the second constructor. If the stream you give can't be used, the constructor throws an exception and open returns false.

The stream given to the constructor receives the data, and so does each stream that you add.

A stream can't be added to itself, whether directly or through others that write to it. This throws an exception.

The added streams are not closed when this one is, even by close_all, so close them yourself.

## Example:
```NVGT
void main() {
	// Write a log both to memory and to a file.
	datastream memory;
	file f("duplicating_example.log", "w");
	duplicating_writer log(memory);
	log.add(f);
	log.write("The game started.\n");
	log.close();
	f.close();
	alert("In memory", memory.str());
	alert("In the file", file_get_contents("duplicating_example.log"));
	file_delete("duplicating_example.log");
}
```
