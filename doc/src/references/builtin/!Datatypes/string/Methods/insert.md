# insert
Insert a string into another string at a given position.

`void string::insert(uint pos, const string&in other);`

## Arguments:
* uint pos: the index to insert the other string at.
* const string&in other: the string to insert.

## Remarks:
Please note this modifies the calling string. To keep the original you will need to make a copy.

If pos is greater than the length of the string, an exception is thrown. A position equal to the length appends the text.

## Example:
```NVGT
void main() {
	string text = "a sword";
	text.insert(2, "rusty ");
	alert("Text", text); // a rusty sword
}
```
