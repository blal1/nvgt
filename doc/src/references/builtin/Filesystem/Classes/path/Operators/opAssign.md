# opAssign
Assign a path to this object.

1. `spec::path& path::opAssign(const spec::path&in other);`
2. `spec::path& path::opAssign(const string&in path);`

## Arguments:
* const spec::path&in other (1): another path object to copy.
* const string&in path (2): a path string to parse and assign.

## Returns:
spec::path&: this path.

## Remarks:
When assigning from a string, it is parsed in the style of the platform the script runs on. An exception is thrown if it isn't a valid path.

## Example:
```NVGT
void main() {
	spec::path p;
	p = "sounds/door.ogg"; // Parses the string.
	alert("Assigned", p.filename); // Displays door.ogg.
	spec::path other("D:/Data");
	p = other; // Copies the other path.
	alert("Copied", p);
}
```
