# printf
Insert values into a text and write it to the error output of the console.

`void printf(const string&in format, const ?&in value0 = null, const ?&in value1 = null, ...);`

## Arguments:
* const string&in format: the text to write, in which `%0` stands for the first value, `%1` for the second and so on.
* const ?&in value0, value1 and so on: up to 16 values of any type.

## Remarks:
Despite its name, this function doesn't use the format codes of the C language, such as `%d` and `%s`. A percent sign that isn't followed by a digit is written as it is. A value can be used several times and in any order.

Unlike print and println, this function writes to the standard error stream. Both normally appear in the same console, but the text of printf is missing if you redirect only the standard output of your program to a file. To write formatted text to the standard output, call `println()` with the result of the format method of strings, which uses the same placeholders.

No line break is added, so end the text with `\n` if you want one.

## Example:
```NVGT
#pragma console
void main() {
	printf("%1 has %0 points.\n", 250, "Alice"); // Alice has 250 points.
	println("%1 has %0 points.".format(250, "Alice")); // The same text, on the standard output.
}
```
