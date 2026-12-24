# autoflush
Whether to call flush automatically after every write. Defaults to false.

`bool autoflush;`

## Remarks:
Set this to true for a log file that must be complete even if the game crashes. Leave it at false when you write a lot of small pieces of data, because sending each of them to the disk separately is slow.

## Example:
```NVGT
void main() {
	file log("autoflush_example.log", "w");
	log.autoflush = true;
	log.write("The game started.\n");
	alert("example", file_get_size("autoflush_example.log")); // Displays 18: the line is already on the disk, though the file is still open.
	log.close();
	file_delete("autoflush_example.log");
}
```
