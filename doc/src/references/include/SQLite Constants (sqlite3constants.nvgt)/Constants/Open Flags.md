# Open Flags

Flags for controlling how SQLite databases are opened.

## Constants

```nvgt
int SQLITE_OPEN_READONLY = 0x00000001;      // Open in read-only mode
int SQLITE_OPEN_READWRITE = 0x00000002;     // Open in read-write mode
int SQLITE_OPEN_CREATE = 0x00000004;        // Create database if it doesn't exist
int SQLITE_OPEN_DELETEONCLOSE = 0x00000008; // VFS only
int SQLITE_OPEN_EXCLUSIVE = 0x00000010;     // VFS only
int SQLITE_OPEN_AUTOPROXY = 0x00000020;     // VFS only
int SQLITE_OPEN_URI = 0x00000040;           // Interpret filename as URI
int SQLITE_OPEN_MEMORY = 0x00000080;        // Open as in-memory database
int SQLITE_OPEN_MAIN_DB = 0x00000100;       // VFS only
int SQLITE_OPEN_TEMP_DB = 0x00000200;       // VFS only
int SQLITE_OPEN_TRANSIENT_DB = 0x00000400;  // VFS only
int SQLITE_OPEN_MAIN_JOURNAL = 0x00000800;  // VFS only
int SQLITE_OPEN_TEMP_JOURNAL = 0x00001000;  // VFS only
int SQLITE_OPEN_SUBJOURNAL = 0x00002000;    // VFS only
int SQLITE_OPEN_SUPER_JOURNAL = 0x00004000; // VFS only
int SQLITE_OPEN_NOMUTEX = 0x00008000;       // No mutex (multi-thread mode)
int SQLITE_OPEN_FULLMUTEX = 0x00010000;     // Serialized threading mode
int SQLITE_OPEN_SHAREDCACHE = 0x00020000;   // Enable shared cache mode
int SQLITE_OPEN_PRIVATECACHE = 0x00040000;  // Disable shared cache mode
int SQLITE_OPEN_WAL = 0x00080000;           // VFS only
int SQLITE_OPEN_NOFOLLOW = 0x01000000;      // Don't follow symlinks
int SQLITE_OPEN_EXRESCODE = 0x02000000;     // Enable extended result codes
```

## Remarks

These flags are combined using bitwise OR to specify how a database connection should be opened.

The most common combinations are:
- `SQLITE_OPEN_READONLY`: Open existing database for reading only
- `SQLITE_OPEN_READWRITE`: Open existing database for reading and writing
- `SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE`: Open for read/write, create if missing

Flags marked "VFS only" are for use by custom Virtual File System implementations and are not typically used directly by applications.

## Example

```nvgt
#include "sqlite3constants.nvgt"
#pragma plugin nvgt_sqlite

void main() {
    sqlite3 db;
    
    // Open or create a read-write database
    int result = db.open("game_data.db", SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);
    
    if (result != SQLITE_OK) {
        alert("Error", "Cannot open database");
        return;
    }
    
    // Create an in-memory database for temporary data
    sqlite3 temp_db;
    temp_db.open(":memory:", SQLITE_OPEN_READWRITE | SQLITE_OPEN_MEMORY);
    
    // Open a database in read-only mode
    sqlite3 readonly_db;
    readonly_db.open("reference.db", SQLITE_OPEN_READONLY);
    
    db.close();
    temp_db.close();
    readonly_db.close();
}
```
