# unicode
The unicode plugin extends NVGT's string type with comprehensive Unicode text processing capabilities, powered by the uni_algo library. It adds methods for case conversion (including locale-aware variants), Unicode normalization, string comparison and searching, and character property inspection.

To activate it, add the following line to your script:

`#pragma plugin unicode`

## Features
Once loaded, the plugin registers the following methods directly on the `string` type:

* **Case conversion:** `lowercase()`, `uppercase()`, `casefold()`, `titlecase()` and locale-aware variants that accept a locale string (e.g., `"tr"` for Turkish, `"lt"` for Lithuanian)
* **Comparison:** `compare()` and `collate()` for case-sensitive or case-insensitive string comparison
* **Searching:** `find()` for locating substrings with optional case sensitivity
* **Normalization:** `to_nfc()`, `to_nfd()`, `to_nfkc()`, `to_nfkd()`, `to_unaccented()` and corresponding `is_nfc()`, `is_nfd()`, `is_nfkc()`, `is_nfkd()` checks
* **Validation:** `is_valid_unicode()` to check if the string is valid UTF-8
* **Character properties:** `general_category()`, `is_alphabetic()`, `is_numeric()`, `is_alphanumeric()`, `is_whitespace()`, `is_control()`, `is_reserved()`, `is_valid_char()`, `is_valid_scalar()`, `is_supplementary()`, `is_noncharacter()`, `is_surrogate()`, `is_private_use()`
* **Script detection:** `get_script()` and `has_script()` to determine which writing system a character belongs to

The plugin also adds the `unicode::general_category` enum for detailed Unicode category inspection.

## Example
```nvgt
#pragma plugin unicode
void main() {
	// Case conversion
	string text = "Hello World!";
	alert("Lowercase", text.lowercase()); // "hello world!"
	alert("Uppercase", text.uppercase()); // "HELLO WORLD!"
	alert("Titlecase", text.titlecase()); // "Hello World!"
	
	// Casefold for case-insensitive comparison
	string a = "Strasse";
	string b = "STRASSE";
	if (a.casefold() == b.casefold())
		alert("Match", "Casefolded strings match!");
	
	// Locale-aware case conversion (Turkish dotted/dotless i)
	string turkish = "Istanbul";
	alert("Turkish uppercase", turkish.uppercase("tr")); // Shows special Turkish I handling
	
	// Unicode normalization
	string composed = "é"; // e with acute (single codepoint)
	string decomposed = "é"; // e + combining acute (two codepoints)
	if (composed.to_nfd() == decomposed)
		alert("NFD", "Decomposed forms match!");
	if (composed == decomposed.to_nfc())
		alert("NFC", "Composed forms match!");
	
	// Remove accents
	string accented = "café";
	alert("Unaccented", accented.to_unaccented()); // "cafe"
	
	// Character property checks (work on first codepoint)
	alert("Is alphabetic?", "A".is_alphabetic() ? "Yes" : "No"); // Yes
	alert("Is numeric?", "5".is_numeric() ? "Yes" : "No"); // Yes
	alert("Is whitespace?", " ".is_whitespace() ? "Yes" : "No"); // Yes
	
	// General category
	unicode::general_category cat = "A".general_category();
	if (cat == unicode::LU)
		alert("Category", "Uppercase letter!");
	
	// Script detection
	alert("Script", "А".get_script()); // Cyrillic A returns "Cyrl"
	alert("Has Latin?", "A".has_script("Latn") ? "Yes" : "No"); // Yes
	
	// String searching with case sensitivity
	string haystack = "Hello HELLO hello";
	uint64[]@ result = haystack.find("hello", false); // case-insensitive
	alert("Found at", result[0] + " to " + result[1]); // 0 to 5
	
	// Comparison and collation
	int cmp = "apple".compare("Apple", false); // case-insensitive
	alert("Compare", cmp == 0 ? "Equal" : "Different");
}
```
