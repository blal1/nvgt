# regexp_replace
Replace all occurrences of a regular expression pattern in a string.

`string regexp_replace(const string&in text, const string&in pattern, const string&in replacement, int options = RE_UTF8);`

## Arguments:
* const string&in text: the string to perform replacements in.
* const string&in pattern: the regular expression pattern to match.
* const string&in replacement: the replacement string.
* int options = RE_UTF8: a combination of values of the regexp_options enum. All the matches are always replaced, even without RE_GLOBAL.

## Returns:
string: the string with all matches replaced, or an empty string on error.

## Remarks:
This function finds all occurrences of the pattern in the text and replaces them with the replacement string. The pattern is a Perl-compatible regular expression (PCRE).

The replacement string can contain backreferences to captured groups using `$1`, `$2`, etc., and to the whole match using `$0`.

If a pattern such as `x*` matches an empty string, the replacement is inserted at that position and the search goes on after the next character. The end of the text doesn't count as such a position.

If the pattern is invalid, an empty string is returned, not the original text.

For more complex replacement operations, consider using the `regexp` class directly.

## Example:
```NVGT
void main() {
	string text = "The quick brown fox jumps over the lazy dog.";

	// Simple replacement
	string result1 = regexp_replace(text, "fox", "cat");
	alert("Simple", result1);

	// Using regex patterns
	string result2 = regexp_replace(text, "\\b\\w{5}\\b", "*****"); // Replace 5-letter words
	alert("Pattern", result2);

	// Case-insensitive replacement
	string text2 = "Hello HELLO hello";
	string result3 = regexp_replace(text2, "hello", "hi", RE_UTF8 | RE_CASELESS);
	alert("Case-insensitive", result3);
}
```
