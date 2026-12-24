# format_uint
Turn an unsigned whole number into a string with a given width or base.

`string format_uint(uint64 val, const string&in options = "", uint width = 0);`

## Arguments:
* uint64 val: the number.
* const string&in options = "": any combination of the letters below, in any order.
	* `l`: put the text at the left of the field and the padding at the right, instead of the other way around.
	* `0`: fill the field with zeros instead of spaces. This does nothing together with `l`.
	* `h`: write the number in hexadecimal with lowercase letters.
	* `H`: write the number in hexadecimal with uppercase letters.
* uint width = 0: the smallest number of characters to return. A shorter result is padded, a longer one is never cut.

## Returns:
string: the formatted number.

## Remarks:
This is `format_int()` for unsigned numbers. It only makes a difference for those above 9223372036854775807, which `format_int()` would write as negative numbers. The options that concern the sign are accepted but do nothing here.

An exception is thrown if width is greater than 2147483647.

## Example:
```NVGT
void main() {
	uint64 largest = 0xffffffffffffffff;
	alert("The largest uint64", format_uint(largest)); // 18446744073709551615
	alert("The same with format_int", format_int(largest)); // -1
	alert("In hexadecimal", format_uint(48879, "H0", 8)); // 0000BEEF
}
```
