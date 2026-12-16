# dump
Returns a string representation of all properties.

`string database_object::dump(bool multiline_data = false);`

## Arguments:
* bool multiline_data = false: if false, newlines in string values are replaced with " : ".

## Returns:
string: a formatted string with all property names and values.

## Remarks:
Useful for debugging. Blob data is base64 encoded, and serialized dictionaries are deserialized for display.

## Example:

```NVGT
#include "db_props.nvgt"

class profile : database_object {
	database_int id;
	database_string name;
	database_int score;
	
	profile(sqlite3@ db) {
		super(db, "profiles", "id");
		id = database_int("id", "auto");
		name = database_string("name");
		score = database_int("score", 0);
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
