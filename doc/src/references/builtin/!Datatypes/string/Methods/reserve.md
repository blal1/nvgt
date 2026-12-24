# reserve
Allocates enough memory for a string of the given length, without changing the string.

`void string::reserve(uint length);`

## Arguments:
* uint length: the number of bytes to make room for.

## Remarks:
This can save time when you know that you are going to build a long string out of many small pieces with the += operator, because the string then doesn't have to be moved to a larger block of memory several times. For normal strings it makes no noticeable difference.

## Example:
```NVGT
void main() {
	string text;
	text.reserve(20000);
	for (int i = 0; i < 10000; i++) text += "ab";
	alert("Length", text.length()); // 20000
}
```
