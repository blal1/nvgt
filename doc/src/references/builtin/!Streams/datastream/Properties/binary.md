# binary
Chooses whether values are read and written in binary or as text. Defaults to true.

`bool binary;`

## Remarks:
This property changes what read_int, write_int, read_string, write_string, the similar functions for the other types and the `<<` and `>>` operators do:
* If it is true, each value has a fixed form that only a program can read. An int takes 4 bytes, and a string is preceded by its length.
* If it is false, values are written the way a person would read them, and nothing separates them unless you write it yourself. When reading, words and numbers are separated by spaces and line breaks.

It has no effect on read, read_line, read_until, write, or the 7-bit encoded functions. In particular, you don't need to set it to false to read or write a text file with these functions.

The cin, cout and cerr streams have it set to false.

## Example:
```NVGT
void main() {
	datastream ds;
	ds.binary = false;
	ds << "health " << 75 << "\n";
	alert("example", ds.str()); // Displays "health 75".
	string name;
	int value;
	ds.seek(0);
	ds >> name >> value;
	alert("example", value + 1); // Displays 76.
}
```
