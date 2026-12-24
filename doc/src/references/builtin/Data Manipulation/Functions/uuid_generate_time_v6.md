# uuid_generate_time_v6
Generate a new time based UUID whose string sorts in order of creation.

`uuid uuid_generate_time_v6();`

## Returns:
uuid: the new UUID, which is version 6.

## Remarks:
This includes a MAC address of the computer, or a random one if there is none.

## Example:
```NVGT
void main() {
	string[] ids;
	for (int i = 0; i < 3; i++) ids.insert_last(uuid_generate_time_v6().str);
	string[] sorted = ids;
	sorted.sort_ascending();
	alert("Sorted by age", ids == sorted ? "The order hasn't changed." : "The order has changed."); // The order hasn't changed.
}
```
