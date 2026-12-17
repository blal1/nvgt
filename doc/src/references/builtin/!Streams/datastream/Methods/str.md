# str
Get or set the string contents of the datastream.

```
string datastream::str();
void datastream::str(const string&in new_data);
```

## Arguments (setter):
* const string&in new_data: the new string content to set.

## Returns (getter):
string: the current string contents of the stream.

## Remarks:
When a datastream is backed by a string buffer (the default constructor creates one), you can use `str()` to get the entire contents as a string, or `str(new_data)` to replace the contents. This is useful for inspecting what has been written to the stream or for initializing a stream with specific data.

Note that this method only works with datastreams backed by string buffers. For other stream types (like files), it will return an empty string.

## Example:
```nvgt
void main() {
	datastream ds;
	ds.write("Hello ");
	ds.write("World");
	
	string contents = ds.str();
	alert("Contents", contents);
	
	ds.str("New data");
	ds.seek(0);
	alert("After reset", ds.read());
}
```
