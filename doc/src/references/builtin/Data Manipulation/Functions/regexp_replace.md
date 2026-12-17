# regexp_replace
Replace all occurrences of a regular expression pattern in a string.

`string regexp_replace(const string&in subject, const string&in pattern, const string&in replacement, int options = 0);`

## Arguments:
* const string&in subject: the string to perform replacements in.
* const string&in pattern: the regular expression pattern to match.
* const string&in replacement: the replacement string.
* int options: optional regexp_options flags to control matching behavior.

## Returns:
string: the string with all matches replaced, or an empty string on error.

## Remarks:
This function finds all occurrences of the pattern in the subject string and replaces them with the replacement string. The pattern is a Perl-compatible regular expression (PCRE).

The replacement string can contain backreferences to captured groups using `$1`, `$2`, etc.

If the pattern is invalid, an empty string is returned.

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
	string result3 = regexp_replace(text2, "hello", "hi", REGEXP_CASELESS);
	alert("Case-insensitive", result3);
}
```
