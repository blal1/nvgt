# generate_unique_combinations
Initializes the generator to produce all unique combinations of a given size from a set, without repetition or order consideration.

```NVGT
bool generate_unique_combinations(int items, int size);
bool generate_unique_combinations(int items, int min_size, int max_size);
```

## Arguments
* int items: the number of items in the set. Must be at least 3.
* int size: the number of items in each combination. Must be at least 1 and less than items.
* int min_size: the minimum number of items in each combination. Must be at least 1.
* int max_size: the maximum number of items in each combination. Must be less than items.

## Returns
bool: true on success, false if the parameters are invalid. In that case, an enumeration that was already in progress is not affected.

## Remarks
This algorithm generates unique combinations where:
* Each item can appear at most once in a combination
* Order does not matter, so [0, 1] and [1, 0] are considered the same combination (only one is generated)
* The total number of combinations is C(items, size) = items! / (size! * (items - size)!)

When enumerating combinations with 2 items from a set of 4 items, the six possible combinations are:
* [0, 1], [0, 2], [0, 3]
* [1, 2], [1, 3]
* [2, 3]

This is useful for scenarios like scheduling matches between teams where each pair should meet exactly once, or selecting committee members from a group.

The overload with min_size and max_size allows you to generate combinations of varying lengths in a single enumeration.

## Example
```NVGT
void main() {
	// Schedule matches for 4 teams where each pair plays once.
	string[] teams = {"Eagles", "Tigers", "Bears", "Lions"};
	combination gen;
	if (!gen.generate_unique_combinations(4, 2)) {
		alert("Error", "Failed to initialize generator");
		return;
	}
	int[] match;
	string result = "";
	int count = 0;
	while (gen.next(match)) {
		count++;
		result += teams[match[0]] + " vs " + teams[match[1]] + "\n";
	}
	alert("Match Schedule", result + "Total: " + count + " matches");
}
```
