# opDiv
Join two paths using the division operator.

1. `path path::opDiv(const path&in append) const;`
2. `path path::opDiv(const string&in append) const;`

## Arguments:
* const path&in append (1): a path to append.
* const string&in append (2): a path string to append.

## Returns:
path: a new path with the components joined.

## Remarks:
This operator provides a convenient way to build paths by joining components. The `/` operator appends the right operand to the left operand, handling directory separators automatically. This does not modify the original path.

## Example:
```nvgt
void main() {
	path base("C:/Users");
	path docs = base / "Documents";
	path file = docs / "readme.txt";
	alert("Full path", file); // C:/Users/Documents/readme.txt
	// Can also chain:
	path combined = path("C:/") / "Program Files" / "MyApp" / "config.ini";
	alert("Combined", combined);
}
```
