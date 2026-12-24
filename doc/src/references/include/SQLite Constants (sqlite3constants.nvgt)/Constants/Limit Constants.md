# Limit Constants

Constants for querying and setting SQLite runtime limits.

## Constants

```nvgt
int SQLITE_LIMIT_LENGTH = 0;              // Maximum string or BLOB length
int SQLITE_LIMIT_SQL_LENGTH = 1;          // Maximum SQL statement length
int SQLITE_LIMIT_COLUMN = 2;              // Maximum columns in a table/index/view
int SQLITE_LIMIT_EXPR_DEPTH = 3;          // Maximum expression tree depth
int SQLITE_LIMIT_COMPOUND_SELECT = 4;     // Maximum terms in compound SELECT
int SQLITE_LIMIT_VDBE_OP = 5;             // Maximum VDBE instructions
int SQLITE_LIMIT_FUNCTION_ARG = 6;        // Maximum function arguments
int SQLITE_LIMIT_ATTACHED = 7;            // Maximum attached databases
int SQLITE_LIMIT_LIKE_PATTERN_LENGTH = 8; // Maximum LIKE pattern length
int SQLITE_LIMIT_VARIABLE_NUMBER = 9;     // Maximum SQL variables
int SQLITE_LIMIT_TRIGGER_DEPTH = 10;      // Maximum trigger recursion depth
int SQLITE_LIMIT_WORKER_THREADS = 11;     // Maximum worker threads
```

## Remarks

These constants are the first argument of `sqlite3::limit`, which reads or changes a limit of a database connection. You rarely need to change one, unless you execute SQL that comes from somebody else and want to prevent it from using too much memory or time.

## Example

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db(":memory:");
	println("A statement may have up to " + db.limit(SQLITE_LIMIT_SQL_LENGTH, -1) + " bytes.");
	db.limit(SQLITE_LIMIT_SQL_LENGTH, 20); // Now it may only have 20.
	if (db.execute("SELECT 'This is a rather long statement'") != SQLITE_OK) println(db.get_last_error_text());
}
```
