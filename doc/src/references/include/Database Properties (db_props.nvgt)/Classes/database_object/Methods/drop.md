# drop
Deletes this object's row from the database.

`bool database_object::drop();`

## Returns:
bool: true if the deletion was successful, false on error or if the object was never committed or loaded with a query.

## Remarks:
After dropping, the object can be re-committed to create a new row. All properties except auto-incrementing integers are marked as modified so they will be included in the next INSERT.

Check `_last_query_error` for error details if the function returns false.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class record : database_object {
	database_int id("id", "auto");
	database_string data("data");

	record(sqlite3@ db) {
		super(db, "records", "id");
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");

	record r(db);
	db.execute(r.schema);

	r.data = "Test";
	r.commit();
	println("Created record with ID: " + r.id);

	r.drop();
	println("Record deleted");
}
```
