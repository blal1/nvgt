# database_bool
A database property for storing boolean values.

## Constructors:

`database_bool(const string& in column_name);`
`database_bool(const string& in column_name, bool default_value);`

## Arguments:
* column_name: the database column name.
* default_value: optional initial value (marks property as modified).

## Remarks:
Stored as INT8 in the database, as 0 for false and 1 for true. When it is read, any number above 0 counts as true.

The property converts to a bool by itself, so it can be used directly as a condition. It can also be assigned with `=` and compared with `==`.

## Methods:
* `bool get()`: the value.
* `string text()`: the value as a string.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class setting : database_object {
	database_string key("key");
	database_bool enabled("enabled", false);

	setting(sqlite3@ db) {
		super(db, "settings", "key");
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");

	setting s(db);
	db.execute(s.schema);

	s.key = "notifications";
	s.enabled = true;
	s.commit();

	if (s.enabled) {
		println("Notifications are enabled");
	}
}
```
