# generate_permutations
Initializes the generator to produce all permutations (orderings) of a set of items.

```NVGT
bool generate_permutations(int items);
```

## Arguments
* int items: the number of items in the set. Must be at least 1.

## Returns
bool: true on success, false if the parameters are invalid. In that case, an enumeration that was already in progress is not affected.

## Remarks
This algorithm generates all possible orderings of the items in a set. Each permutation contains every item exactly once, but in a different order. The total number of permutations is items! (factorial).

For example, with 3 items, the 6 permutations are:
* [0, 1, 2]
* [0, 2, 1]
* [1, 0, 2]
* [1, 2, 0]
* [2, 0, 1]
* [2, 1, 0]

Permutations are useful for scenarios like determining all possible orderings of a queue, all ways to arrange items, or all possible sequences in which tasks can be performed.

Be careful with the number of items: the factorial function grows extremely fast. For 10 items there are 3,628,800 permutations; for 15 items there are over 1.3 trillion.

## Example
```NVGT
void main() {
	// Find all possible orderings of 3 runners finishing a race.
	string[] runners = {"Alice", "Bob", "Carol"};
	combination gen;
	if (!gen.generate_permutations(3)) {
		alert("Error", "Failed to initialize generator");
		return;
	}
	int[] order;
	string result = "Possible finish orders:\n";
	int count = 0;
	while (gen.next(order)) {
		count++;
		result += count + ". ";
		for (uint i = 0; i < order.length(); i++) {
			if (i > 0) result += ", ";
			result += runners[order[i]];
		}
		result += "\n";
	}
	alert("Race Finishes", result);
}
```
