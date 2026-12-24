# database_string
A database property for storing text or binary data.

## Constructors:

`database_string(const string& in column_name);`
`database_string(const string& in column_name, const string& in default_value);`

## Arguments:
* column_name: the database column name.
* default_value: optional initial value (marks property as modified).

## Properties:
* `blob`: if true, stores as BLOB instead of TEXT (must set before first commit/retrieve).

## Remarks:
The property converts to a string by itself where one is needed, such as in an assignment or in `"Name: " + title`. Functions that accept any type, such as `println()`, need `title.text()` or `string(title)` instead.

## Methods:
These work on the text of the property, which is read from the database first if needed. They behave like the methods of the same name of the `string` class. A method whose name ends in `_this` or that returns nothing changes the property and marks it as modified. The others leave it alone.

* `string text()`: the text as an ordinary string.
* `uint length()`: the length in bytes.
* `bool is_empty()`: true if the text is empty.
* `string upper()` and `string lower()`: the text in upper or lower case.
* `string reverse()`: the text backwards.
* `string substr(uint start = 0, int count = -1)`: a part of the text.
* `string[]@ split(const string&in delim, bool full = true)`: the text divided at each delimiter.
* `string replace(const string&in search, const string&in replace, bool replace_all = true)`: a copy with one text replaced by another.
* `string replace_range(uint start, int count, const string&in text)`: a copy with some of its characters replaced by a text.
* `void replace_this(const string&in search, const string&in replace, bool replace_all = true)`: replaces inside the property.
* `void insert(uint pos, const string&in other)`: inserts a text at a position.
* `void erase(uint pos, int count = -1)`: removes characters, by default everything from the position on.
* `void resize(uint count)`: changes the length in bytes.
* `int find(const string&in text, int start = 0)` and `int rfind(const string&in text, int start = -1)`: the position of the first or last occurrence, or -1.
* `int find_first_of(const string&in text, int start = 0)` and `int find_last_of(const string&in text, int start = -1)`: the position of the first or last character that is one of those given, or -1.
* `int find_first_not_of(const string&in text, int start = 0)` and `int find_last_not_of(const string&in text, int start = -1)`: the position of the first or last character that isn't one of those given, or -1.
* `bool is_upper()`, `bool is_lower()`, `bool is_alphabetic()`, `bool is_digits()`, `bool is_alphanumeric()` and `bool is_punctuation()`: what the text consists of.

The operators are `=`, `==`, `<` and the other comparisons, `+`, `+=`, and `[]`, which reads or replaces one character.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class document : database_object {
	database_int id("id", "auto");
	database_string title("title", "Untitled");
	database_string content("content");

	document(sqlite3@ db) {
		super(db, "documents", "id");
		content.blob = true; // Store as binary
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");

	document d(db);
	db.execute(d.schema);

	d.title = "My Document";
	d.content = "Hello, World!";
	d.commit();

	// String methods work directly
	println("Title length: " + d.title.length());
	println("Upper: " + d.title.upper());
}
```
