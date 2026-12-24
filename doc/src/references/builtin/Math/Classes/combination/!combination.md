# combination
The combination class contains algorithms to enumerate arbitrarily large combinations and permutations of elements in a given set.

`combination();`

## Remarks
Enumerating combinations of elements is useful in many different scenarios. An example is when you have a set of sports teams, all of which must play against every other team at least once but no more than that. Another example which requires a different type of combination is the traditional game of rock, paper, scissors. There we want to find each combination of two that the three items can form, in every possible order including the same item appearing twice.

The combination class facilitates exactly these types of enumerations. You start by calling one of the generate methods depending on which algorithm you want:
* `generate_all_combinations` - generates all combinations including repetitions in all possible orders
* `generate_unique_combinations` - generates only unique combinations without repetition or order consideration
* `generate_permutations` - generates all permutations (orderings) of the items

After calling a generate method, you repeatedly call the `next` method to retrieve each combination in an array. You continue doing this until the `next` method returns false. At this point you will have enumerated all possible combinations that the algorithm searches for. The array then still contains the last combination, whereas BGT emptied it.

When you call one of the generate methods you need to specify the number of items that you have in your set, as well as how many items you want in each combination (except for permutations which always use all items). The `next` method fills your array with numbers ranging from 0 to the number of items minus 1, representing indices into your original set.

Note that many of these algorithms have the potential to quickly generate millions or billions of combinations depending on the size of your set and the number of items in the combinations. Be very careful when you start working with larger sets, so that you don't attempt to process an enormous number of combinations.

## Example
```NVGT
void main() {
	// We have 4 sports teams and we want each of them to play against every other team once, but no more than that.
	string[] teams = {"Eagles", "Tigers", "Bears", "Lions"};
	combination gen;
	if (!gen.generate_unique_combinations(teams.length(), 2)) {
		alert("Error", "Failed to initialize combination generator");
		return;
	}
	int[] match;
	string result = "Match schedule:\n";
	int count = 0;
	while (gen.next(match)) {
		count++;
		result += count + ". " + teams[match[0]] + " vs " + teams[match[1]] + "\n";
	}
	alert("Schedule", result + "\nTotal matches: " + count);
}
```
