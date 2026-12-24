# commit
Saves all modified properties to the database.

`bool database_object::commit();`

## Returns:
bool: true if the commit was successful, false on error.

## Remarks:
If this is a new object (not yet in the database), `commit` performs an INSERT. For existing objects, it performs an UPDATE with only the modified properties.

If the row exists already and no properties have been modified, the function returns true without performing any database operations. A new object needs at least one modified property, and a property with a default value counts as modified.

If the primary column is a text column and a row with the same key already exists, inserting returns true but the values are not stored. The object is considered to exist from then on, so properties you change afterwards are written. To change an existing row, load it with a query instead, see `postconstruct`.

Check `_last_query_error` for error details if the function returns false.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class item : database_object {
	database_int id("id", "auto");
	database_string name("name");

	item(sqlite3@ db) {
		super(db, "items", "id");
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");

	item i(db);
	db.execute(i.schema);

	i.name = "Test Item";

	if (i.commit()) {
		println("Item saved!");
	} else {
		println("Error: " + i._last_query_error);
	}
}
```
