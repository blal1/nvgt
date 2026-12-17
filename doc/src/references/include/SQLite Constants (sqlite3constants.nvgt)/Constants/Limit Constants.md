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

These constants are used with SQLite's limit functions to query or modify runtime limits. Limits help control resource usage and prevent certain types of denial-of-service attacks.

Default limits are typically very generous and rarely need adjustment for normal applications.

## Example

```nvgt
#include "sqlite3constants.nvgt"

void describe_limit(int limit_id) {
    switch (limit_id) {
        case SQLITE_LIMIT_LENGTH:
            println("Maximum string/BLOB length");
            break;
        case SQLITE_LIMIT_SQL_LENGTH:
            println("Maximum SQL statement length");
            break;
        case SQLITE_LIMIT_COLUMN:
            println("Maximum columns in table/index/view");
            break;
        case SQLITE_LIMIT_FUNCTION_ARG:
            println("Maximum function arguments");
            break;
        case SQLITE_LIMIT_ATTACHED:
            println("Maximum attached databases");
            break;
        default:
            println("Limit ID: " + limit_id);
    }
}
```
