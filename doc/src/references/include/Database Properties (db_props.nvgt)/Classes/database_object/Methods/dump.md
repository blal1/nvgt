# dump
Returns a string representation of all properties.

`string database_object::dump(bool multiline_data = false);`

## Arguments:
* bool multiline_data = false: if false, newlines in string values are replaced with " : ".

## Returns:
string: one line per property with its column name and value, separated by carriage return and line feed characters.

## Remarks:
Useful for debugging. Blob data is base64 encoded, and serialized dictionaries are deserialized for display.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class profile : database_object {
	database_int id("id", "auto");
	database_string name("name");
	database_int score("score", 0);

	profile(sqlite3@ db) {
		super(db, "profiles", "id");
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");

	profile p(db);
	p.name = "TestUser";
	p.score = 500;

	println(p.dump());
	// Output:
	// id=0
	// name=TestUser
	// score=500
}
```
