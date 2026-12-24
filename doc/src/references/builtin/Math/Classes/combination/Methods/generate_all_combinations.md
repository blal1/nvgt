# generate_all_combinations
Initializes the generator to produce all combinations of a given size from a set, including repetitions in all possible orders.

```NVGT
bool generate_all_combinations(int items, int size);
bool generate_all_combinations(int items, int min_size, int max_size);
```

## Arguments
* int items: the number of items in the set. Must be at least 2.
* int size: the number of items in each combination. Must be at least 1, and can be greater than items since repetitions are allowed.
* int min_size: the minimum number of items in each combination. Must be at least 1.
* int max_size: the maximum number of items in each combination. Must be greater than or equal to min_size.

## Returns
bool: true on success, false if the parameters are invalid. In that case, an enumeration that was already in progress is not affected.

## Remarks
This algorithm generates all possible combinations where:
* The same item can appear multiple times in a single combination
* Order matters, so [0, 1] and [1, 0] are considered different combinations
* The total number of combinations is items^size

When enumerating combinations with 2 items from a set of 3 items, the nine possible combinations are:
* [0, 0], [0, 1], [0, 2]
* [1, 0], [1, 1], [1, 2]
* [2, 0], [2, 1], [2, 2]

The overload with min_size and max_size allows you to generate combinations of varying lengths in a single enumeration. The generator will start with combinations of min_size elements and progress up to max_size.

## Example
```NVGT
void main() {
	// Enumerate all possible outcomes of rock, paper, scissors for two players.
	string[] choices = {"Rock", "Paper", "Scissors"};
	combination gen;
	if (!gen.generate_all_combinations(3, 2)) {
		alert("Error", "Failed to initialize generator");
		return;
	}
	int[] outcome;
	string result = "";
	while (gen.next(outcome)) {
		result += choices[outcome[0]] + " vs " + choices[outcome[1]] + "\n";
	}
	alert("All Outcomes", result);
}
```
