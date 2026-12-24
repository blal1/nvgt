# random_get_state
Get the current state of the default random number generator.

`string random_get_state();`

## Returns:
string: base64 text representing the current state of the default random generator, or an empty string if the default generator is one that was written in a script.

## Remarks:
A computer can't invent truly random numbers on its own. A random number generator is a calculation that starts from some initial value, the seed, and turns it into a long series of numbers that look random. If it starts from the same place, it produces the same series. NVGT seeds the default generator with random bytes from the operating system when the program starts, which is why you get different numbers on every run without doing anything.

This function saves the point that the default generator has reached in its series. Passing the result to `random_set_state()`, even in a later run of the program, makes the generator continue from that point again. This is useful for:
* Loading a saved game so that the same random events follow
* Debugging by reproducing the exact random sequence that caused an issue
* Recording and replaying a game or a simulation

The format of the state string is specific to the class of the default generator and should be treated as opaque.

If you need a reproducible series that the rest of your program doesn't interfere with, create your own generator object instead, see `random_interface`.

## Example:
```NVGT
string three_numbers() {
	return random(1, 10) + ", " + random(1, 10) + ", " + random(1, 10);
}

void main() {
	string state = random_get_state();
	alert("Three numbers", three_numbers());
	random_set_state(state);
	alert("The same three numbers", three_numbers());
	alert("Three new numbers", three_numbers());
}
```
