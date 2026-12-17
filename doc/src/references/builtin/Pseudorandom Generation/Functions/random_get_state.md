# random_get_state
Get the current state of the default random number generator.

`string random_get_state();`

## Returns:
string: an encoded string representing the current state of the default random generator.

## Remarks:
This function saves the internal state of the default random number generator. The state can be restored later using `random_set_state()` to reproduce the same sequence of random numbers.

This is useful for:
* Saving and loading game state with deterministic random sequences
* Debugging by reproducing the exact random sequence that caused an issue
* Synchronizing random number generation between clients in multiplayer games

The format of the state string is specific to the random generator implementation and should be treated as opaque.

## Example:
```NVGT
void main() {
	// Save the current state
	string state = random_get_state();
	
	// Generate some numbers
	int[] first;
	for (int i = 0; i < 5; i++)
		first.insert_last(random(1, 100));
	
	// Restore the state
	random_set_state(state);
	
	// Generate the same numbers
	int[] second;
	for (int i = 0; i < 5; i++)
		second.insert_last(random(1, 100));
	
	// Verify they match
	bool match = true;
	for (uint i = 0; i < first.length(); i++) {
		if (first[i] != second[i]) match = false;
	}
	alert("Sequences match", match ? "yes" : "no");
}
```
