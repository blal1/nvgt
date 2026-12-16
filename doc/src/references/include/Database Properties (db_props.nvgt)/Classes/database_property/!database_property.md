# database_property
Base class for all database property types.

## Remarks:
This is an internal base class. You'll typically use one of the derived property types:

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
* `retrieved`: Whether the value has been loaded from the database
* `modified`: Whether the value has been changed since last commit

## Example:

```NVGT
#include "db_props.nvgt"

class entity : database_object {
	database_string name;
	database_int count;
	database_double rate;
	database_bool active;
	database_list tags;
	
	entity(sqlite3@ db) {
		super(db, "entities", "name");
		name = database_string("name");
		name.type_extra = "NOT NULL UNIQUE";
		count = database_int("count", 0);
		rate = database_double("rate", 1.0);
		active = database_bool("active", true);
		tags = database_list("tags");
		postconstruct();
	}
}
```
