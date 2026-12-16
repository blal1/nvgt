# database_bool
A database property for storing boolean values.

## Constructors:

`database_bool(const string& in column_name);`
`database_bool(const string& in column_name, bool default_value);`

## Arguments:
* column_name: the database column name.
* default_value: optional initial value (marks property as modified).

## Remarks:
Stored as INT8 in the database (0 for false, non-zero for true).

## Example:

```NVGT
#include "db_props.nvgt"

class setting : database_object {
	database_string key;
	database_bool enabled;
	
	setting(sqlite3@ db) {
		super(db, "settings", "key");
		key = database_string("key");
		enabled = database_bool("enabled", false);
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
