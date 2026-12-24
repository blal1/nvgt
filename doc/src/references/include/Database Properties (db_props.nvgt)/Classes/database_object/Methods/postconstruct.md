# postconstruct
Finalizes object construction and optionally loads values from a query.

`void database_object::postconstruct(sqlite3statement@ s = null);`

## Arguments:
* sqlite3statement@ s = null: optional statement result to load property values from.

## Remarks:
You must call this method at the end of every database_object subclass constructor. It:

1. Marks the construction of the object as finished.
2. If a statement is provided, loads values into the properties whose column names match those of the current row. The row is then known to exist, so `commit()` updates it.
3. In that case, marks all properties as not modified.

The statement must have just returned SQLITE_ROW from `step()`. Columns without a matching property are ignored, and properties without a matching column are fetched later when you use them, so select the primary column too.

If you're creating a new object (not loading from database), pass null or omit the parameter.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class entity : database_object {
	database_int id("id", "auto");
	database_string name("name");

	entity(sqlite3@ db, sqlite3statement@ s = null) {
		super(db, "entities", "id");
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
