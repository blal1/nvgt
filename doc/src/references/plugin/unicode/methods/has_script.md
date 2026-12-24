# has_script
Checks whether the first character of a string is used in a given script (writing system).

`bool string::has_script(const string& script) const;`

## Arguments:
* const string& script: the four letter ISO 15924 code of a script, such as "Latn".

## Returns:
bool: true if the character is used in this script, false otherwise.

## Remarks:
Some common codes:
* "Latn": Latin
* "Cyrl": Cyrillic
* "Grek": Greek
* "Arab": Arabic
* "Hebr": Hebrew
* "Deva": Devanagari, used for Hindi among others
* "Hani": Han, the Chinese characters that are also used in Japanese
* "Hira" and "Kana": the Japanese hiragana and katakana
* "Zyyy": common characters that aren't tied to a script, such as digits and most punctuation

A character that is shared by a few scripts gives true for each of them.

Only the first character of the string is examined. Characters other than English letters, digits and common punctuation take several bytes in a string, so `text.substr(i, 1)` doesn't work to go through them. The example shows how to do it.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

bool contains_script(const string&in text, const string&in script) {
	uint i = 0;
	while (i < text.length()) {
		// Every byte of a character after its first one has a value from 0x80 to 0xBF.
		uint size = 1;
		while (i + size < text.length() && (character_to_ascii(text.substr(i + size, 1)) & 0xC0) == 0x80) size++;
		if (text.substr(i, size).has_script(script)) return true;
		i += size;
	}
	return false;
}

void main() {
	println("A".has_script("Latn")); // true
	println("A".has_script("Cyrl")); // false
	// Many Cyrillic letters look or sound like Latin ones, so somebody could use them to imitate the name of another player.
	println(contains_script("paypal", "Cyrl")); // false
	println(contains_script("p\u0430ypal", "Cyrl")); // true, the first a is Cyrillic
}
```
