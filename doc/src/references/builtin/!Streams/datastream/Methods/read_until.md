# read_until
Read up to and including a given piece of text.

`string read_until(const string&in text, bool require_full);`

## Arguments:
* const string&in text: the text to look for.
* bool require_full: true to look for the whole text, false to stop at its first character.

## Returns:
string: everything from the current position up to and including the text that was found, or the rest of the stream if it wasn't found. It is an empty string if text is empty or if there was nothing left to read.

## Remarks:
When require_full is false, only the first character of text is used and the rest is ignored. This is different from BGT, where the similar argument decided whether to stop at any of the characters.

The text that was looked for is part of the returned string, unless the end of the stream was reached first. Remove it if you don't need it, as in the example.

When require_full is true, use a text whose first character isn't repeated just before it in the data. For example, looking for a carriage return and a line feed in data that contains two carriage returns followed by a line feed misses that place and continues to the next one. If the stream ends in the middle of the text you look for, an extra byte of value 255 is added to the result.

## Example:
```NVGT
void main() {
	datastream ds("name=Alex;level=5;");
	while (true) {
		string setting = ds.read_until(";", false);
		if (setting.empty()) break;
		if (setting.ends_with(";")) setting = setting.substr(0, setting.length() - 1);
		alert("Setting", setting); // Displays "name=Alex", then "level=5".
	}
}
```
