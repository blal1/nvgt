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

* `parent`: a weak reference to the object that the property belongs to
* `type`: the SQL type used in the schema, such as TEXT or INTEGER. It can't be set

## Common Methods:
* `bool retrieve()`: reads the value from the database again, replacing the one in the object. Returns false if the row can't be found or there is another error, which `_last_query_error` of the object then describes. This is called for you when you first use a property.
* `string text()`: the value as a string.

There are other forms, `bool retrieve(sqlite3statement@ s, int idx)` and `bool retrieve(sqlite3statement@ s, int idx, database_object@ p)`, and a method `bind`, with which `database_object` passes values from and to a statement. You only need them to write a property type of your own: derive a class from `database_property` and override `string get_type() property`, `bool bind(sqlite3statement@ s, int idx)`, `bool retrieve(sqlite3statement@ s, int idx, sqlite3@ db)` and `string text()`. The constructor of your class must call `super(column_name)`, that is `database_property(const string&in column_name)`, which adds the property to the object that is being created.
Every property type can also be created as a copy of another, as in `database_int copy(user.score);`. The copy has the value but isn't registered as a column of any object.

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
