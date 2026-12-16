# database_object
Base class for creating database-backed objects with typed properties.

`database_object(sqlite3@ db, const string& in table, const string& in primary_column = "rowid");`

## Arguments:
* sqlite3@ db: handle to an open SQLite3 database.
* const string& in table: name of the database table for this object type.
* const string& in primary_column = "rowid": column name used as the primary key.

## Remarks:
This is the base class you extend to create your own database objects. In your constructor:

1. Call `super(db, "table_name", "primary_column")`
2. Define your properties using `database_string`, `database_int`, etc.
3. Call `postconstruct(s)` where `s` is an optional sqlite3statement to load from

## Example:

```NVGT
#include "db_props.nvgt"

class product : database_object {
	database_int id;
	database_string name;
	database_double price;
	database_bool in_stock;
	
	product(sqlite3@ db, sqlite3statement@ s = null) {
		super(db, "products", "id");
		id = database_int("id", "auto");
		name = database_string("name");
		price = database_double("price", 0.0);
		in_stock = database_bool("in_stock", true);
		postconstruct(s);
	}
}
```
