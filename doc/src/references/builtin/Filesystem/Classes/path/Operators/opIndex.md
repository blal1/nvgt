# opIndex
Get a directory component at the specified level.

`const string& path::get_opIndex(int directory_level) const property;`

## Arguments:
* int directory_level: the zero-based index of the directory level to retrieve.

## Returns:
const string&: the directory name at the specified level.

## Remarks:
Level 0 is the first directory, not counting the device. The depth property gives the number of directories. An index equal to depth returns the filename, and a larger or negative one throws an exception.

## Example:
```NVGT
void main() {
	spec::path p("sounds/monsters/wolf/howl.ogg");
	alert("Depth", p.depth); // Displays 3.
	for (int i = 0; i < p.depth; i++) alert("Directory " + i, p[i]); // Displays sounds, monsters, then wolf.
	alert("Filename", p[p.depth]); // Displays howl.ogg.
}
```
