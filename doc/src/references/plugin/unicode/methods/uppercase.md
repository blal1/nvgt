# uppercase
Converts a string to uppercase.

1. `string string::uppercase() const;`
2. `string string::uppercase(const string& locale) const;`

## Arguments (2):
* const string& locale: a language such as "tr", or a language and region such as "tr-TR".

## Returns:
string: the converted string.

## Remarks:
The plugin follows the case rules of the Unicode standard for all scripts. The result can have more characters than the original, as the German letter ß becomes SS.

The second version also applies the rules of a language. Those of Turkish (tr), Azerbaijani (az), Lithuanian (lt) and Greek (el) differ from the general ones. For example, a small i becomes a capital I with a dot in Turkish, and accents are removed in Greek. Any other locale gives the same result as the first version.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("hello world!".uppercase()); // HELLO WORLD!
	println("straße".uppercase()); // STRASSE
	println("i".uppercase()); // I
	println("i".uppercase("tr")); // İ, with a dot
}
```
