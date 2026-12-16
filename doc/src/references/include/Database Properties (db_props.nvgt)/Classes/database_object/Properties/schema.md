# schema
Generates a CREATE TABLE statement based on the object's properties.

`string database_object::schema { get; }`

## Remarks:
This property generates SQL that creates a table matching the object's property definitions. It includes:

* Column names and types
* Primary key designation
* Any extra type modifiers (NOT NULL, UNIQUE, etc.)

The generated SQL uses "CREATE TABLE IF NOT EXISTS" so it's safe to execute multiple times.

## Example:

```NVGT
#include "db_props.nvgt"

class player : database_object {
	database_int id;
	database_string name;
	database_int level;
	
	player(sqlite3@ db) {
		super(db, "players", "id");
		id = database_int("id", "auto");
		name = database_string("name");
		name.type_extra = "NOT NULL";
		level = database_int("level", 1);
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");
	
	player p(db);
	println(p.schema);
	// Output: CREATE TABLE IF NOT EXISTS 'players' (id INTEGER PRIMARY KEY, name TEXT NOT NULL, level INTEGER);
	
	db.execute(p.schema);
}
```
