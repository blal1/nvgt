# reset
Resets the state of the combination generator, stopping any active enumeration.

```NVGT
void reset();
```

## Remarks
After calling this method, the `active` property will be false and you must call one of the `generate_*` methods before you can call `next` again.

This method is useful if you want to stop an enumeration early and start a new one, or if you want to free the internal state of the generator.

## Example
```NVGT
void main() {
	combination gen;
	gen.generate_all_combinations(5, 3);
	int[] combo;
	int count = 0;
	// Only process the first 10 combinations
	while (count < 10 && gen.next(combo)) {
		count++;
	}
	// Stop the enumeration and start fresh
	gen.reset();
	alert("Status", "Generator active: " + gen.active); // false
}
```
