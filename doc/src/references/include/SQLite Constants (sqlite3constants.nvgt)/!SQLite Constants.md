# SQLite Constants (sqlite3constants.nvgt)

This include provides constant definitions for use with the `nvgt_sqlite` plugin. It defines result codes, open flags, authorization codes, limit constants, data types, and status codes matching the official SQLite C API.

## Overview

When working with SQLite databases through the `nvgt_sqlite` plugin, you'll often need to check result codes, specify open modes, or identify column types. This include provides all the standard SQLite constants as global variables.

## Usage

```nvgt
#include "sqlite3constants.nvgt"
#pragma plugin nvgt_sqlite

void main() {
    sqlite3 db;
    int result = db.open("mydata.db", SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);
    
    if (result != SQLITE_OK) {
        alert("Error", "Failed to open database: " + db.errmsg());
        return;
    }
    
    // ... use the database ...
    db.close();
}
```

## Constant Categories

### Result Codes

Primary result codes returned by SQLite functions to indicate success or the type of error:

| Constant | Value | Description |
|----------|-------|-------------|
| SQLITE_OK | 0 | Successful result |
| SQLITE_ERROR | 1 | Generic error |
| SQLITE_INTERNAL | 2 | Internal logic error in SQLite |
| SQLITE_PERM | 3 | Access permission denied |
| SQLITE_ABORT | 4 | Callback routine requested an abort |
| SQLITE_BUSY | 5 | The database file is locked |
| SQLITE_LOCKED | 6 | A table in the database is locked |
| SQLITE_NOMEM | 7 | A malloc() failed |
| SQLITE_READONLY | 8 | Attempt to write a readonly database |
| SQLITE_INTERRUPT | 9 | Operation terminated by sqlite3_interrupt() |
| SQLITE_IOERR | 10 | Some kind of disk I/O error occurred |
| SQLITE_CORRUPT | 11 | The database disk image is malformed |
| SQLITE_NOTFOUND | 12 | Unknown opcode in sqlite3_file_control() |
| SQLITE_FULL | 13 | Insertion failed because database is full |
| SQLITE_CANTOPEN | 14 | Unable to open the database file |
| SQLITE_PROTOCOL | 15 | Database lock protocol error |
| SQLITE_SCHEMA | 17 | The database schema changed |
| SQLITE_TOOBIG | 18 | String or BLOB exceeds size limit |
| SQLITE_CONSTRAINT | 19 | Abort due to constraint violation |
| SQLITE_MISMATCH | 20 | Data type mismatch |
| SQLITE_MISUSE | 21 | Library used incorrectly |
| SQLITE_AUTH | 23 | Authorization denied |
| SQLITE_RANGE | 25 | 2nd parameter to sqlite3_bind out of range |
| SQLITE_NOTADB | 26 | File opened that is not a database file |
| SQLITE_ROW | 100 | sqlite3_step() has another row ready |
| SQLITE_DONE | 101 | sqlite3_step() has finished executing |

### Open Flags

Flags for opening database connections:

| Constant | Value | Description |
|----------|-------|-------------|
| SQLITE_OPEN_READONLY | 0x00000001 | Open in read-only mode |
| SQLITE_OPEN_READWRITE | 0x00000002 | Open in read-write mode |
| SQLITE_OPEN_CREATE | 0x00000004 | Create if doesn't exist |
| SQLITE_OPEN_URI | 0x00000040 | Interpret filename as URI |
| SQLITE_OPEN_MEMORY | 0x00000080 | Open as in-memory database |
| SQLITE_OPEN_NOMUTEX | 0x00008000 | No mutex (multi-thread unsafe) |
| SQLITE_OPEN_FULLMUTEX | 0x00010000 | Serialized threading mode |
| SQLITE_OPEN_SHAREDCACHE | 0x00020000 | Enable shared cache |
| SQLITE_OPEN_PRIVATECACHE | 0x00040000 | Disable shared cache |

### Data Types

SQLite fundamental data types:

| Constant | Value | Description |
|----------|-------|-------------|
| SQLITE_INTEGER | 1 | 64-bit signed integer |
| SQLITE_FLOAT | 2 | 64-bit IEEE floating point |
| SQLITE3_TEXT | 3 | String (UTF-8 or UTF-16) |
| SQLITE_BLOB | 4 | Binary large object |
| SQLITE_NULL | 5 | NULL value |

## See Also

- nvgt_sqlite plugin documentation
- Official SQLite documentation at https://sqlite.org/
