# active
Indicates whether the combination generator is currently in the process of generating combinations.

```NVGT
bool active { get; }
```

## Remarks
This property is true after successfully calling one of the `generate_*` methods and before the `next` method returns false (indicating all combinations have been enumerated) or the `reset` method is called.

You can use this property to check if an enumeration is in progress before attempting to retrieve combinations.

## Example
```NVGT
void main() {
	combination gen;
	alert("Before generate", "Active: " + gen.active); // false
	gen.generate_permutations(3);
	alert("After generate", "Active: " + gen.active); // true
	int[] result;
	while (gen.next(result)) { }
	alert("After exhausted", "Active: " + gen.active); // false
}
```
