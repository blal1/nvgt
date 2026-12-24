# lowercase
Converts a string to lowercase.

1. `string string::lowercase() const;`
2. `string string::lowercase(const string& locale) const;`

## Arguments (2):
* const string& locale: a language such as "tr", or a language and region such as "tr-TR".

## Returns:
string: the converted string.

## Remarks:
The plugin follows the case rules of the Unicode standard for all scripts, including those where the result depends on the surrounding letters. For example, a Greek capital sigma becomes a different small letter at the end of a word.

The second version also applies the rules of a language. Those of Turkish (tr), Azerbaijani (az) and Lithuanian (lt) differ from the general ones. For example, a capital I becomes a dotless i in Turkish. Any other locale gives the same result as the first version.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

void main() {
	println("HELLO WORLD!".lowercase()); // hello world!
	println("I".lowercase()); // i
	println("I".lowercase("tr")); // ı, the dotless i
}
```
