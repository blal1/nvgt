# database_int
A database property for storing integers.

## Constructors:

`database_int(const string& in column_name);`
`database_int(const string& in column_name, int64 default_value);`
`database_int(const string& in column_name, const string& in modifier);`

## Arguments:
* column_name: the database column name.
* default_value: optional initial value (marks property as modified).
* modifier: pass "auto" for an id that the database chooses. Any other text has no effect.

## Remarks:
When used with the "auto" modifier on the primary column, leave the property alone and it receives the id of the row when a new object is committed.

The value is an int64 while you use it in the script.

The usual operators for integers work directly: `=`, the comparisons such as `==` and `<`, `+`, `-`, `*`, `/`, `%`, `**`, `++`, `--`, the bitwise operators `&`, `|`, `^`, `<<`, `>>` and `>>>`, and the forms that assign, such as `+=`. The ones that change the property mark it as modified.

The property converts to an int64 by itself where one is needed. Functions that accept any type, such as `println()`, need `value.get()`.

## Properties:
* `bool autoincrementing`: true if the property was created with the "auto" modifier.

## Methods:
* `int64 get()`: the value.
* `string text()`: the value as a string.
* `void set_autoincrement_value(int64 v)`: called by `commit()` to store the id that the database chose. It does nothing without the "auto" modifier, and you don't need to call it.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class counter : database_object {
	database_int id("id", "auto");
	database_int value("value", 0);

	counter(sqlite3@ db) {
		super(db, "counters", "id");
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
