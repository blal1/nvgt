# active
This property will be true if a stream is opened, false otherwise.

`const bool active;`

## Remarks:
Check this after creating a file with its constructor, since the constructor can't return whether the file could be opened. An active stream can still have reached its end or be in error, see the good property for that.

## Example:
```NVGT
void main() {
	file f("a file that does not exist.txt", "r");
	if (!f.active) alert("example", "The file could not be opened.");
}
```
