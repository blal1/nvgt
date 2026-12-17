# Data Types

SQLite fundamental data type constants.

## Constants

```nvgt
int SQLITE_INTEGER = 1;  // 64-bit signed integer
int SQLITE_FLOAT = 2;    // 64-bit IEEE floating point number
int SQLITE3_TEXT = 3;    // String (UTF-8, UTF-16LE, or UTF-16BE)
int SQLITE_BLOB = 4;     // Binary large object
int SQLITE_NULL = 5;     // NULL value
```

## Remarks

SQLite uses a dynamic type system where values can be stored in any column regardless of the column's declared type. These constants identify the actual storage type of a value.

Note that `SQLITE3_TEXT` uses a "3" suffix to avoid conflicts with existing C macros in some environments. This is consistent with the official SQLite C API.

When retrieving values from a database, you can use these constants with column type functions to determine how to interpret the data.

## Example

```nvgt
#include "sqlite3constants.nvgt"
#pragma plugin nvgt_sqlite

void describe_column_type(int type) {
    switch (type) {
        case SQLITE_INTEGER:
            println("Column contains an integer");
            break;
        case SQLITE_FLOAT:
            println("Column contains a floating-point number");
            break;
        case SQLITE3_TEXT:
            println("Column contains text");
            break;
        case SQLITE_BLOB:
            println("Column contains binary data");
            break;
        case SQLITE_NULL:
            println("Column is NULL");
            break;
        default:
            println("Unknown type: " + type);
    }
}
```
