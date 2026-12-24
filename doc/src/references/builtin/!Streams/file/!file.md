# file
Reads and writes a file on disk.

1. `file();`
2. `file(const string&in path, const string&in mode, const string&in encoding = "", int byteorder = STREAM_BYTE_ORDER_NATIVE);`

## Arguments (2):
* const string&in path: the path of the file.
* const string&in mode: how to open the file, such as "r" to read it or "w" to write it. See the open function for the full list.
* const string&in encoding = "": the text encoding for strings, see the datastream class.
* int byteorder = STREAM_BYTE_ORDER_NATIVE: the byte order for numbers, see the datastream class.

## Remarks:
All the functions for reading, writing and moving in the file are those of the datastream class, where they are documented. The file class only adds the size property and its own version of open.

A file created without arguments is not connected to anything until you call open, which returns whether it worked. If you use the second constructor, check the active property instead.

Close the file as soon as you are done. This makes sure that everything is on the disk, and lets other programs, or another part of your game, use the file.

If you only want the whole contents of a small file, the file_get_contents and file_put_contents functions do everything in one call.

If you come from BGT, this class works in a similar way with these differences:
* The file is always read and written exactly as it is. In BGT, text mode converted line endings. Use line_converting_reader and line_converting_writer for this.
* The position property is named pos, and reached_end is named eof. The eof property only becomes true after a read that went past the end, so test what the read returned rather than eof alone.
* Reading everything up to the end is done with `read()`, without an argument.

## Example:
```NVGT
void main() {
	// Write a list of scores.
	file f;
	if (!f.open("scores_example.txt", "w")) {
		alert("Error", "The scores could not be saved.");
		return;
	}
	f.write("Alex: 1200\n");
	f.write("Sam: 950\n");
	f.close();
	// Read it back line by line.
	if (!f.open("scores_example.txt", "r")) {
		alert("Error", "The scores could not be loaded.");
		return;
	}
	string message;
	while (true) {
		string line = f.read_line();
		if (f.fail) break;
		message += line + ". ";
	}
	f.close();
	alert("Scores", message);
	file_delete("scores_example.txt");
}
```
