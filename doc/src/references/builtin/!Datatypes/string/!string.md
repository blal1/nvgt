# string
Holds text, or any other sequence of bytes.

1. `string();`
2. `string(const string&in other);`
3. `string(T value);`
4. `string(const ?&in value1, const ?&in value2 = null, ...);`

## Arguments:
* const string&in other (2): the string to copy.
* T value (3): a number or boolean to convert to text. T is one of int, uint, int64, uint64, float, double or bool. A boolean becomes "true" or "false".
* value1, value2 and so on (4): up to 16 values of any printable types. The result contains them all, separated by spaces.

## Remarks:
Text in a script is written between double or single quotes. The escape sequences and the other ways of writing strings are described in the AngelScript Language Reference.

A string is a series of bytes. NVGT uses the UTF-8 encoding for text, in which the letters, digits and signs of English take one byte each and other characters two to four. The length of a string, and all positions passed to or returned by its methods, count bytes. For "été", length returns 5. The methods that deal with kinds of characters, such as upper, is_alphabetic and reverse, understand UTF-8.

Positions begin with 0. Methods that look for something return -1 if they don't find it.

Many methods exist in two versions. The normal one, such as lower, returns a changed copy and leaves the string as it is. The one whose name ends with _this, such as lower_this, changes the string itself. A common mistake is to write `text.lower();` alone, which has no effect.

Strings can also contain binary data, including zero bytes. The functions that read files or receive network packets return such strings.

There are no handles to strings. To pass a string to a function without copying it, declare the parameter as `const string&in`.

## Example:
```NVGT
void main() {
	string name = "Ada";
	string text = "Hello, " + name + "! You have " + 3 + " lives.";
	alert("Text", text);
	alert("Length", text.length());
	alert("First character", text[0]); // H
	string list = string("Values:", 5, 2.5, true);
	alert("List", list); // Values: 5 2.5 true
}
```
