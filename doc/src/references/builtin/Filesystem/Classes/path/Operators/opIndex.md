# opIndex
Get a directory component at the specified level.

`const string& path::get_opIndex(int directory_level) const property;`

## Arguments:
* int directory_level: the zero-based index of the directory level to retrieve.

## Returns:
const string&: the directory name at the specified level.

## Remarks:
This operator provides indexed access to directory components. Level 0 is the first directory after the root/device. Use the depth property to determine how many directory levels exist in the path.

## Example:
```nvgt
void main() {
	path p("C:/Users/Documents/Projects/MyApp");
	alert("Depth", p.depth); // 4
	alert("Level 0", p[0]); // Users
	alert("Level 1", p[1]); // Documents
	alert("Level 2", p[2]); // Projects
	alert("Level 3", p[3]); // MyApp
}
```
