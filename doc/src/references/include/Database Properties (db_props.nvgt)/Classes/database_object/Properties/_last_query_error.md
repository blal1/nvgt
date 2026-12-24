# _last_query_error
Contains error information from the last database operation.

`string database_object::_last_query_error;`

## Remarks:
This property is set when `commit`, `drop`, or property retrieval operations fail. It's cleared to an empty string on successful operations.

Check this property after a failed operation to get details about what went wrong.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class test_obj : database_object {
	database_int id("id", "auto");

	database_string name("name");

	test_obj(sqlite3@ db) {
		super(db, "test", "id");
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");

	test_obj t(db);
	t.name = "example";
	// The table was never created, so this fails.

	if (!t.commit()) {
		println("Error: " + t._last_query_error);
	}
}
```
