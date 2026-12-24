# format_float
Turn a number into a string with a given number of decimal places.

`string format_float(double val, const string&in options = "", uint width = 0, uint precision = 0);`

## Arguments:
* double val: the number.
* const string&in options = "": any combination of the letters below, in any order.
	* `l`: put the text at the left of the field and the padding at the right, instead of the other way around.
	* `0`: fill the field with zeros instead of spaces. This does nothing together with `l`.
	* `+`: always write the sign, so that positive numbers start with a plus.
	* a space: write a space in front of numbers that aren't negative, so that they line up with negative ones.
	* `e`: use scientific notation, such as 1.5e+03.
	* `E`: use scientific notation with an uppercase E.
* uint width = 0: the smallest number of characters to return. A shorter result is padded, a longer one is never cut.
* uint precision = 0: the number of digits after the decimal point.

## Returns:
string: the formatted number.

## Remarks:
With the default precision of 0 the number is rounded to a whole number, so `format_float(3.14)` is "3". Pass the number of decimal places you want.

Trailing zeros are kept. The number is rounded to the nearest value that has the wanted number of places. When it is exactly in the middle, the even digit is chosen, so both 1.5 and 2.5 become 2 without decimal places.

To round a number that you go on calculating with, use `round()`.

An exception is thrown if width or precision is greater than 2147483647.

## Example:
```NVGT
void main() {
	double price = 3.5;
	alert("Price", format_float(price, "", 0, 2)); // 3.50
	alert("Change", format_float(0.256, "+", 0, 1)); // +0.3
	alert("Scientific", format_float(1500, "e", 0, 1)); // 1.5e+03
	alert("Without a precision", format_float(3.14)); // 3
}
```
