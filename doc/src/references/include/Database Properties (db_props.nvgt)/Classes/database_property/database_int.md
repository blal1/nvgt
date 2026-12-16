# database_int
A database property for storing 64-bit integers.

## Constructors:

`database_int(const string& in column_name);`
`database_int(const string& in column_name, int64 default_value);`
`database_int(const string& in column_name, const string& in modifier);`

## Arguments:
* column_name: the database column name.
* default_value: optional initial value (marks property as modified).
* modifier: special modifier; "auto" enables auto-increment behavior.

## Remarks:
When used with the "auto" modifier on the primary column, the property automatically receives the row ID after insertion.

Supports all standard integer operators (+, -, *, /, %, ++, --, bitwise operations).

## Example:

```NVGT
#include "db_props.nvgt"

class counter : database_object {
	database_int id;
	database_int value;
	
	counter(sqlite3@ db) {
		super(db, "counters", "id");
		id = database_int("id", "auto");
		value = database_int("value", 0);
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");
	
	counter c(db);
	db.execute(c.schema);
	
	c.value = 10;
	c.commit();
	
	c.value++;
	c.value += 5;
	c.commit();
	
	println("Value: " + c.value); // 16
}
```
