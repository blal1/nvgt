# subst
Substitute matches in text with a replacement string.

1. `int regexp::subst(string& text, uint64 offset, const string&in replacement, int options = RE_UTF8) const;`
2. `int regexp::subst(string& text, const string&in replacement, int options = RE_UTF8) const;`

## Arguments:
* string& text: the text to modify (passed by reference, modified in place).
* uint64 offset (1): position in the text to start substitution.
* const string&in replacement: the replacement string.
* int options = RE_UTF8: regex options (default: RE_UTF8). Use RE_GLOBAL to replace all occurrences.

## Returns:
int: the number of substitutions made.

## Remarks:
If the offset is greater than the length of the text, nothing is replaced.

This method modifies the input string in place. By default, only the first match is replaced. Add RE_GLOBAL to the options to replace all matches.

The replacement string can reference captured groups using $1, $2, etc. Use $0 for the entire match.

If a pattern such as `x*` matches an empty string, the replacement is inserted at that position and the search goes on after the next character. The end of the text doesn't count as such a position.

## Example:
```NVGT
void main() {
	regexp re("\\b(\\w+)@(\\w+\\.\\w+)\\b");
	string text = "Contact: alice@example.com or bob@test.org";
	// Replace first email only:
	int count = re.subst(text, "[email hidden]");
	alert("Modified", text); // Contact: [email hidden] or bob@test.org
	// Replace all emails:
	text = "Contact: alice@example.com or bob@test.org";
	count = re.subst(text, "[$1 at $2]", RE_UTF8 | RE_GLOBAL);
	alert("Modified", text); // Contact: [alice at example.com] or [bob at test.org]
	alert("Replacements", count); // 2
}
```
