# format_int
Turn a whole number into a string with a given width, sign or base.

`string format_int(int64 val, const string&in options = "", uint width = 0);`

## Arguments:
* int64 val: the number.
* const string&in options = "": any combination of the letters below, in any order.
	* `l`: put the text at the left of the field and the padding at the right, instead of the other way around.
	* `0`: fill the field with zeros instead of spaces. This does nothing together with `l`.
	* `+`: always write the sign, so that positive numbers start with a plus.
	* a space: write a space in front of numbers that aren't negative, so that they line up with negative ones.
	* `h`: write the number in hexadecimal with lowercase letters.
	* `H`: write the number in hexadecimal with uppercase letters.
* uint width = 0: the smallest number of characters to return. A shorter result is padded, a longer one is never cut.

## Returns:
string: the formatted number.

## Remarks:
Without options and width, this gives the same result as `string(val)`.

A negative number written in hexadecimal gives the 16 digits of its 64 bit representation.

An exception is thrown if width is greater than 2147483647.

To write several values into one text, see the `format()` method of the string class. For a number spoken in words, see `number_to_words()`.

## Example:
```NVGT
void main() {
	int minutes = 4, seconds = 7;
	alert("Time left", format_int(minutes) + ":" + format_int(seconds, "0", 2)); // 4:07
	alert("Score change", format_int(25, "+")); // +25
	alert("In hexadecimal", format_int(255, "h")); // ff
	alert("A padded field", "[" + format_int(42, "", 6) + "] [" + format_int(42, "l", 6) + "]"); // [    42] [42    ]
}
```
