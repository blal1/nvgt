# get_script
Returns the script (writing system) of the first character in a string.

`string string::get_script() const;`

## Returns:
string: the four letter ISO 15924 code of the script, such as "Latn" for Latin.

## Remarks:
Most programs need to know whether a character belongs to a certain script, for which has_script() is better suited. It also handles characters that are used in several scripts, and its documentation lists common codes.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("A".get_script()); // Latn
	println("\u03B1".get_script()); // Grek, a Greek alpha
	println("5".get_script()); // Zyyy, a common character
}
```
