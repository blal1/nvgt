# str
Get or set the string contents of the datastream.

1. `string str();`
2. `void str(const string&in new_data);`

## Arguments (2):
* const string&in new_data: the new string content to set.

## Returns (1):
string: the current string contents of the stream.

## Remarks:
When a datastream is backed by a string buffer (the default constructor creates one), `str()` returns its entire contents without changing the position, and `str(new_data)` replaces the contents and goes back to the beginning. This is the simplest way to get everything that was written to a stream, since there is no need to seek first.

This method only exists in the datastream class itself, not in file and the other streams. If a datastream handle refers to one of those, it returns an empty string.

## Example:
```NVGT
void main() {
	datastream ds;
	ds.write("Hello ");
	ds.write("World");
	
	string contents = ds.str();
	alert("Contents", contents);
	
	ds.str("New data");
	alert("After reset", ds.read());
}
```
