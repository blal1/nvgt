# database_object
Base class for creating database-backed objects with typed properties.

`database_object(sqlite3@ db, const string& in table, const string& in primary_column = "rowid");`

## Arguments:
* sqlite3@ db: handle to an open SQLite3 database, which must stay open for as long as you use the object.
* const string& in table: name of the database table for this object type.
* const string& in primary_column = "rowid": name of the column that identifies a row. One of the properties must have this column name, or else `commit()` fails.

## Remarks:
This is the base class you extend to create your own database objects:

1. Declare the properties in the class, using `database_string`, `database_int` and so on with their constructor arguments.
2. In the constructor, call `super(db, "table_name", "primary_column")` first.
3. Change any settings of the properties, such as `type_extra`.
4. Call `postconstruct(s)` last, where `s` is an optional sqlite3statement to load from.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class product : database_object {
	database_int id("id", "auto");
	database_string name("name");
	database_double price("price", 0.0);
	database_bool in_stock("in_stock", true);

	product(sqlite3@ db, sqlite3statement@ s = null) {
		super(db, "products", "id");
		postconstruct(s);
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");
	product p(db);
	db.execute(p.schema);
	p.name = "Lantern";
	p.price = 4.5;
	p.commit();
	println(p.name + " costs " + p.price + (p.in_stock ? ", in stock" : ", sold out"));
}
```
