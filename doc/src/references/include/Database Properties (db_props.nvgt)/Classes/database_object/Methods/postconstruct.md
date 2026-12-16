# postconstruct
Finalizes object construction and optionally loads values from a query.

`void database_object::postconstruct(sqlite3statement@ s = null);`

## Arguments:
* sqlite3statement@ s = null: optional statement result to load property values from.

## Remarks:
You must call this method at the end of every database_object subclass constructor. It:

1. Resets the global construction pointer
2. If a statement is provided, loads values into properties based on column names
3. Marks loaded properties as not modified

If you're creating a new object (not loading from database), pass null or omit the parameter.

## Example:

```NVGT
#include "db_props.nvgt"

class entity : database_object {
	database_int id;
	database_string name;
	
	entity(sqlite3@ db, sqlite3statement@ s = null) {
		super(db, "entities", "id");
		id = database_int("id", "auto");
		name = database_string("name");
		postconstruct(s); // Always call this last!
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");
	
	entity e(db);
	db.execute(e.schema);
	
	e.name = "Entity 1";
	e.commit();
	
	// Load from query
	sqlite3statement@ s = db.prepare("SELECT * FROM entities WHERE id = 1");
	if (s.step() == SQLITE_ROW) {
		entity loaded(db, s);
		println("Loaded: " + string(loaded.name));
	}
}
```
