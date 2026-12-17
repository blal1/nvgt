# string_distance
Calculate the edit distance (Levenshtein distance) between two strings.

`uint string_distance(const string&in string1, const string&in string2, uint insert_cost = 1, uint delete_cost = 1, uint replace_cost = 1);`

## Arguments:
* const string&in string1: the first string.
* const string&in string2: the second string.
* uint insert_cost: the cost of inserting a character (default 1).
* uint delete_cost: the cost of deleting a character (default 1).
* uint replace_cost: the cost of replacing a character (default 1).

## Returns:
uint: the minimum edit distance between the two strings.

## Remarks:
The Levenshtein distance measures the minimum number of single-character edits (insertions, deletions, or substitutions) required to transform one string into another.

This is useful for:
* Fuzzy string matching
* Spell checking
* Finding similar strings
* Detecting typos

The optional cost parameters allow you to weight different types of edits differently. For example, you might want insertions to cost less than substitutions if you're looking for substring matches.

Note that this function uses significant memory proportional to the product of the string lengths, so it should not be used on very long strings.

## Example:
```NVGT
void main() {
	// Basic distance calculation
	uint dist1 = string_distance("kitten", "sitting");
	alert("kitten -> sitting", dist1 + " edits");
	
	uint dist2 = string_distance("hello", "hallo");
	alert("hello -> hallo", dist2 + " edit");
	
	// Find closest match in a list
	string[] words = {"apple", "apricot", "banana", "grape", "orange"};
	string search = "appel"; // Misspelled "apple"
	
	string closest;
	uint min_dist = 999;
	for (uint i = 0; i < words.length(); i++) {
		uint d = string_distance(search, words[i]);
		if (d < min_dist) {
			min_dist = d;
			closest = words[i];
		}
	}
	alert("Did you mean", closest + "? (distance: " + min_dist + ")");
}
```
