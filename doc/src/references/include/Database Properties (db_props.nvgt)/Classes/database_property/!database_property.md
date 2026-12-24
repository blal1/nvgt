# database_property
Base class for all database property types.

## Remarks:
This is an internal base class. Use one of the derived property types:

* `database_string`: Text or blob data
* `database_int`: 64-bit integers
* `database_double`: Floating-point numbers
* `database_bool`: Boolean values
* `database_list`: String arrays

All property types support:
* Lazy loading from the database
* Automatic change tracking
* Implicit conversion to their native type
* Standard operators appropriate to their type

## Common Properties:
* `column_name`: The database column name
* `type_extra`: Additional SQL modifiers (e.g., "NOT NULL", "UNIQUE")
* `retrieved`: Whether the value has been loaded from the database. This is managed by the include
* `modified`: Whether the value has been changed since the last commit. Assigning or changing the property sets this for you

Set `type_extra` in the constructor of your class, before postconstruct() and before you use the schema.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class entity : database_object {
	database_string name("name");
	database_int count("count", 0);
	database_double rate("rate", 1.0);
	database_bool active("active", true);
	database_list tags("tags");

	entity(sqlite3@ db) {
		super(db, "entities", "name");
		name.type_extra = "NOT NULL UNIQUE";
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");
	entity e(db);
	println(e.schema);
	println("The rate is " + e.rate + " and modified is " + e.rate.modified);
}
```
