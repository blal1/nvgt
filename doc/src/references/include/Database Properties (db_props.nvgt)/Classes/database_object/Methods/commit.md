# commit
Saves all modified properties to the database.

`bool database_object::commit();`

## Returns:
bool: true if the commit was successful, false on error.

## Remarks:
If this is a new object (not yet in the database), `commit` performs an INSERT. For existing objects, it performs an UPDATE with only the modified properties.

If no properties have been modified, the function returns true without performing any database operations.

Check `_last_query_error` for error details if the function returns false.

## Example:

```NVGT
#include "db_props.nvgt"

class item : database_object {
	database_int id;
	database_string name;
	
	item(sqlite3@ db) {
		super(db, "items", "id");
		id = database_int("id", "auto");
		name = database_string("name");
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
