# sqlite3statement
Represents a prepared SQL statement that can be executed multiple times with different parameters.

## Remarks:
Statements are created with `sqlite3::prepare()`, there is no constructor. This is how you use one:

1. Create the statement with `db.prepare()`, and check that it isn't null.
2. Set the values of the parameters with the methods whose names begin with bind. The first parameter has the index 1.
3. Call `step()`. It returns SQLITE_ROW for each row of the result, and SQLITE_DONE at the end. Statements that don't return rows give SQLITE_DONE at once.
4. After each SQLITE_ROW, read the values with the methods whose names begin with column. The first column has the index 0.
5. Call `reset()` before you bind other values and execute the statement again.

A statement that isn't finished may keep the database locked for other programs, so reset it or let go of the handle if you stop reading early.

## Example:
```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db(":memory:");
	db.execute("CREATE TABLE players (name TEXT, score INTEGER)");
	db.execute("INSERT INTO players VALUES ('Alice', 1500), ('Bob', 2300), ('Sam', 700)");
	sqlite3statement@ query = db.prepare("SELECT name, score FROM players WHERE score > ?");
	if (@query == null) {
		println(db.get_last_error_text());
		return;
	}
	int[] minimums = {1000, 2000};
	for (uint i = 0; i < minimums.length(); i++) {
		println("More than " + minimums[i] + ":");
		query.bind_int(1, minimums[i]);
		while (query.step() == SQLITE_ROW)
			println(query.column_text(0) + ": " + query.column_int(1));
		query.reset();
	}
}
```
