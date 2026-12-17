# opAssign
Assign a path to this object.

1. `path& path::opAssign(const path&in other);`
2. `path& path::opAssign(const string&in path);`

## Arguments:
* const path&in other (1): another path object to copy.
* const string&in path (2): a path string to parse and assign.

## Returns:
path&: a reference to this path after assignment.

## Remarks:
When assigning from a string, the path is parsed according to the native platform conventions.

## Example:
```nvgt
void main() {
	path p;
	p = "C:/Users/Documents/file.txt";
	alert("Assigned", p.filename);
	path other("D:/Data");
	p = other;
	alert("Copied", p.device);
}
```
