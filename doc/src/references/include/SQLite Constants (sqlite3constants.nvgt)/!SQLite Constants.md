# SQLite Constants (sqlite3constants.nvgt)

This include defines the constants of SQLite for use with the `sqlite3` and `sqlite3statement` classes of the nvgt_sqlite plugin. They have the same names and values as in the C library, so the documentation at https://sqlite.org/ applies to them.

They are divided into these groups, each of which has a page of its own:

* Result codes tell you whether a call succeeded, and if not why.
* Open flags are used to open a database.
* Data types are the possible types of a value in a table.
* Authorization codes are used in the callback of `sqlite3::set_authorizer`.
* Limit constants are used with `sqlite3::limit`.
* Status codes are defined for completeness, the plugin has no function that uses them.

In spite of their name, these are ordinary global variables of the type int. Never assign a value to one of them. They can't be used as the labels of a switch statement either, as those must be constants, so compare values with if and else if instead.

The `sqlite_pack` class doesn't need this include, because the plugin itself provides its constants.

## Example

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db;
	if (db.open(":memory:", SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE) != SQLITE_OK) {
		println("Failed to open the database: " + db.get_last_error_text());
		return;
	}
	if (db.execute("SELECT * FROM players") == SQLITE_ERROR)
		println("As expected, there is an error: " + db.get_last_error_text());
	db.close();
}
```
