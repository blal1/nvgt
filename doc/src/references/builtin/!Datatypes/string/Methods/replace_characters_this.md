# replace_characters_this
Replace a group of characters with another group of characters, modifying the calling string.

`string& string::replace_characters_this(const string&in characters, const string&in replace_with);`

## Arguments:
* const string&in characters: The list of characters to replace.
* const string&in replace_with: The characters to replace them with.

## Returns:
string&: a reference to the calling string with the replacements applied.

## Remarks:
Characters are replaced in sequence: The first character in the list is replaced with the first character in the replace string, the second with the second and so on. Thus, with "ld" and "bb", "ladies" becomes "babies".

The comparison is case-sensitive, so "LD" and "bb" would leave "ladies" as it is.

If the replacement string is shorter than the character list, the characters in the list without a counterpart are erased. An empty replacement string thus deletes all characters in the list.

If the replacement string is longer than the character list, excess characters are ignored.

The replacement works byte by byte, so only use ASCII characters in both lists.

## Example:
```NVGT
void main() {
	string text = "1.234,50";
	text.replace_characters_this(".,", ",.");
	alert("Number", text); // 1,234.50
}
```
