# random_set_state
Restore the state of the default random number generator.

`bool random_set_state(const string&in state);`

## Arguments:
* const string&in state: the state string from a previous call to `random_get_state()`. If this is empty, the generator is seeded again with random bytes from the operating system.

## Returns:
bool: true if the state was successfully restored, false if the state string was invalid or if the default generator is one that was written in a script.

## Remarks:
After restoring a state, the generator produces the same sequence of random numbers that it produced after the state was saved. See `random_get_state()` for an explanation and for ways to use this.

The state must have been saved while a generator of the same class was the default one. The string doesn't have to come from the same run of the program, so you can write it to a file.

If this fails, `get_last_error()` and `get_last_error_text()` tell you why.

## Example:
```NVGT
void main() {
	string state = random_get_state();
	int[] original;
	for (int i = 0; i < 10; i++) original.insert_last(random(1, 1000));
	if (!random_set_state(state)) {
		alert("Error", "Failed to restore state");
		return;
	}
	bool all_match = true;
	for (int i = 0; i < 10; i++) {
		if (random(1, 1000) != original[i]) all_match = false;
	}
	alert("All values match", all_match ? "yes" : "no"); // yes
}
```
