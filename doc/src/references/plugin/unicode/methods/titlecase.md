# titlecase
Capitalizes the first letter of each word and converts the other letters to lowercase.

1. `string string::titlecase() const;`
2. `string string::titlecase(const string& locale) const;`

## Arguments (2):
* const string& locale: a language such as "tr", or a language and region such as "tr-TR".

## Returns:
string: the converted string.

## Remarks:
All words are treated alike. The plugin doesn't know which short words a title in a given language should leave in lowercase.

The second version also applies the rules of a language. Those of Turkish (tr), Azerbaijani (az), Lithuanian (lt) and Dutch (nl) differ from the general ones. For example, both letters of ij are capitalized at the beginning of a Dutch word. Any other locale gives the same result as the first version.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("THE QUICK BROWN FOX".titlecase()); // The Quick Brown Fox
	println("ijsselmeer".titlecase()); // Ijsselmeer
	println("ijsselmeer".titlecase("nl")); // IJsselmeer
}
```
