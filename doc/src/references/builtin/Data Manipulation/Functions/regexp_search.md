# regexp_search
Check if a regular expression pattern exists anywhere in a string.

`bool regexp_search(const string&in text, const string&in pattern, int options = RE_UTF8);`

## Arguments:
* const string&in text: the string to search in.
* const string&in pattern: the regular expression pattern to search for.
* int options = RE_UTF8: a combination of values of the regexp_options enum.

## Returns:
bool: true if the pattern is found anywhere in the text, false otherwise or if the pattern is not valid.

## Remarks:
This function searches for a pattern anywhere within the text, unlike `regexp_match()` which requires the entire string to match the pattern.

Use this function when you want to know if a pattern exists in a string without needing to extract the matched text.

For extracting matches or performing more complex operations, use the `regexp` class.

## Example:
```NVGT
void main() {
	string text = "Contact us at support@example.com for help.";

	// Check if string contains an email address
	bool has_email = regexp_search(text, "[\\w.-]+@[\\w.-]+\\.[a-zA-Z]{2,}");
	alert("Contains email", has_email ? "yes" : "no");

	// Check for phone number format
	string text2 = "Call 555-123-4567 today!";
	bool has_phone = regexp_search(text2, "\\d{3}-\\d{3}-\\d{4}");
	alert("Contains phone", has_phone ? "yes" : "no");

	// Case-insensitive search
	bool found = regexp_search("HELLO world", "hello", RE_UTF8 | RE_CASELESS);
	alert("Case-insensitive found", found ? "yes" : "no");
}
```
