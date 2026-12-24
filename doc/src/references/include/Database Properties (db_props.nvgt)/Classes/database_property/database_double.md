# database_double
A database property for storing floating-point numbers.

## Constructors:

`database_double(const string& in column_name);`
`database_double(const string& in column_name, double default_value);`

## Arguments:
* column_name: the database column name.
* default_value: optional initial value (marks property as modified).

## Remarks:
Stored as FLOAT in the database.

The usual operators for numbers work directly: `=`, the comparisons such as `==` and `<`, `+`, `-`, `*`, `/`, `%`, `**`, `++`, `--`, and the forms that assign, such as `+=`. The ones that change the property mark it as modified.

The property converts to a double or a string by itself where one is needed. Functions that accept any type, such as `println()`, need `price.get()`.

## Methods:
* `double get()`: the value.
* `string text()`: the value as a string.

## Example:

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "db_props.nvgt"

class measurement : database_object {
	database_int id("id", "auto");
	database_double temperature("temperature", 0.0);
	database_double humidity("humidity", 0.0);

	measurement(sqlite3@ db) {
		super(db, "measurements", "id");
		postconstruct();
	}
}

void main() {
	sqlite3 db;
	db.open(":memory:");

	measurement m(db);
	db.execute(m.schema);

	m.temperature = 23.5;
	m.humidity = 65.2;
	m.commit();

	println("Temperature: " + m.temperature);
}
```
