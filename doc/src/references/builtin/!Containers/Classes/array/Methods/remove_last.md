# remove_last
Removes the last item from the array.

1. `void array::remove_last();`
2. `void array::pop_back();`

## Remarks:
Calling this method on an empty array will throw an index out of bounds exception.

## Example:
```NVGT
void main() {
	string[] items = {"sword", "lamp", "rope"};
	items.remove_last();
	alert("Items", join(items, ", ")); // sword, lamp
}
```
