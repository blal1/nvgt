# delete_all
This method deletes all keys from the dictionary.

1. `void dictionary::delete_all();`
2. `void dictionary::clear();`

## Example:
```NVGT
void main() {
	dictionary data = {{"a", 1}, {"b", 2}};
	data.delete_all();
	alert("Size", data.size()); // 0
}
```
