# random_set_state
Restore the state of the default random number generator.

`bool random_set_state(const string&in state);`

## Arguments:
* const string&in state: the encoded state string from a previous call to `random_get_state()`.

## Returns:
bool: true if the state was successfully restored, false if the state string was invalid.

## Remarks:
This function restores the internal state of the default random number generator from a previously saved state. After restoring, the generator will produce the same sequence of random numbers it would have produced from that point.

The state string must have been obtained from `random_get_state()` and should not be modified.

## Example:
```NVGT
void main() {
	// Save state
	string state = random_get_state();
	
	// Generate and remember some numbers
	int[] original;
	for (int i = 0; i < 10; i++)
		original.insert_last(random(1, 1000));
	
	// Restore and verify
	if (random_set_state(state)) {
		bool all_match = true;
		for (int i = 0; i < 10; i++) {
			if (random(1, 1000) != original[i])
				all_match = false;
		}
		alert("All values match", all_match ? "yes" : "no");
	} else {
		alert("Error", "Failed to restore state");
	}
}
```
