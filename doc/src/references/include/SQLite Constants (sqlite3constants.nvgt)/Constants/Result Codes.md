# Result Codes

SQLite primary result codes indicating success or error conditions.

## Constants

```nvgt
int SQLITE_OK = 0;           // Successful result
int SQLITE_ERROR = 1;        // Generic error
int SQLITE_INTERNAL = 2;     // Internal logic error in SQLite
int SQLITE_PERM = 3;         // Access permission denied
int SQLITE_ABORT = 4;        // Callback routine requested an abort
int SQLITE_BUSY = 5;         // The database file is locked
int SQLITE_LOCKED = 6;       // A table in the database is locked
int SQLITE_NOMEM = 7;        // A malloc() failed
int SQLITE_READONLY = 8;     // Attempt to write a readonly database
int SQLITE_INTERRUPT = 9;    // Operation terminated by sqlite3_interrupt()
int SQLITE_IOERR = 10;       // Some kind of disk I/O error occurred
int SQLITE_CORRUPT = 11;     // The database disk image is malformed
int SQLITE_NOTFOUND = 12;    // Unknown opcode in sqlite3_file_control()
int SQLITE_FULL = 13;        // Insertion failed because database is full
int SQLITE_CANTOPEN = 14;    // Unable to open the database file
int SQLITE_PROTOCOL = 15;    // Database lock protocol error
int SQLITE_EMPTY = 16;       // Internal use only
int SQLITE_SCHEMA = 17;      // The database schema changed
int SQLITE_TOOBIG = 18;      // String or BLOB exceeds size limit
int SQLITE_CONSTRAINT = 19;  // Abort due to constraint violation
int SQLITE_MISMATCH = 20;    // Data type mismatch
int SQLITE_MISUSE = 21;      // Library used incorrectly
int SQLITE_NOLFS = 22;       // Uses OS features not supported on host
int SQLITE_AUTH = 23;        // Authorization denied
int SQLITE_FORMAT = 24;      // Not used
int SQLITE_RANGE = 25;       // 2nd parameter to sqlite3_bind out of range
int SQLITE_NOTADB = 26;      // File opened that is not a database file
int SQLITE_NOTICE = 27;      // Notifications from sqlite3_log()
int SQLITE_WARNING = 28;     // Warnings from sqlite3_log()
int SQLITE_ROW = 100;        // sqlite3_step() has another row ready
int SQLITE_DONE = 101;       // sqlite3_step() has finished executing
```

## Remarks

These are the primary result codes returned by most SQLite functions. `SQLITE_OK` (0) indicates success; any other value indicates an error or special condition.

The two most commonly used non-error codes are `SQLITE_ROW` and `SQLITE_DONE`, which are returned by `sqlite3_step()` when iterating through query results.

## Example

```nvgt
#include "sqlite3constants.nvgt"
#pragma plugin nvgt_sqlite

void check_result(int result, const string&in operation) {
    switch (result) {
        case SQLITE_OK:
            println(operation + " succeeded");
            break;
        case SQLITE_BUSY:
            println(operation + " failed: database is busy, try again");
            break;
        case SQLITE_LOCKED:
            println(operation + " failed: table is locked");
            break;
        case SQLITE_READONLY:
            println(operation + " failed: database is read-only");
            break;
        case SQLITE_CONSTRAINT:
            println(operation + " failed: constraint violation");
            break;
        default:
            println(operation + " failed with code: " + result);
    }
}
```
