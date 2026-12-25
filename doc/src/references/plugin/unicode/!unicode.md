# unicode
The unicode plugin adds methods to the string class that follow the rules of the Unicode standard for all languages. It can convert between upper and lower case, compare and search text, normalize it, remove accents, and tell what kind of character something is. It is based on the uni_algo library.

To activate it, add the following line to your script:

`#pragma plugin unicode`

## Do I need it?
The string class can do much of this already, see its documentation. Converting to lower or upper case with lower() and upper(), and checking whether text consists of letters, digits or spaces, don't need a plugin. Use this one if you want to:

* Compare text regardless of case in any language, with casefold() or compare().
* Sort a list of names or words so that accented letters are next to the others, with collate().
* Recognize the same text if it was written in different ways, with to_nfc() or to_nfkc().
* Search without regard to accents, with to_unaccented().
* Check whether text that comes from elsewhere is valid UTF-8, with is_valid_unicode().

## Methods
* Changing case: lowercase(), uppercase(), titlecase() and casefold(). The first 3 can apply the rules of a language such as Turkish.
* Comparing and searching: compare(), collate() and find().
* Normalizing: to_nfc(), to_nfd(), to_nfkc(), to_nfkd() and to_unaccented(), as well as is_nfc(), is_nfd(), is_nfkc() and is_nfkd() to check whether a string is in one of these forms.
* Checking a whole string: is_valid_unicode().
* Examining the first character of a string: general_category(), get_script(), has_script(), is_numeric(), is_control(), is_private_use(), is_reserved(), is_noncharacter(), is_supplementary(), is_surrogate(), is_valid_char() and is_valid_scalar().

The plugin also adds the `unicode::general_category` enum.

## Requirements
The plugin works on all platforms except iOS, where games can't load plugins, and has one library, unicode, without further dependencies. Its methods can be called from any thread, and there is nothing to call in a loop.

The uni_algo library is in the public domain, or under the MIT license if you prefer. The tables of characters in it are made from the data files of the Unicode Consortium, which have a license of their own that requires a notice. It's in the file 3rd_party_licenses.html that comes with NVGT.

## Remarks:
All methods expect strings in UTF-8, which is what NVGT uses for the text in your script. None of them change the string that they are called on.

## Example:
```NVGT
#pragma console
#pragma plugin unicode

bool by_collation(const string&in a, const string&in b) {
	return a.collate(b, false) < 0;
}

// Turn a name into a form that is the same regardless of case, accents and the way it was typed.
string simplify(const string&in name) {
	return name.to_nfkc().to_unaccented().casefold();
}

void main() {
	string[] players = {"Zoé", "Émile", "adam", "Eric"};
	players.sort(by_collation);
	println(join(players, ", ")); // adam, Eric, Émile, Zoé
	string wanted = "emile";
	for (uint i = 0; i < players.length(); i++) {
		if (simplify(players[i]) == simplify(wanted)) println("Found " + players[i]);
	}
	println("straße".uppercase()); // STRASSE
}
```
