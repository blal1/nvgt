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

Pass these flags to `sqlite3::open` or the constructor of `sqlite3`, combined with the `|` operator. You need one of these combinations, to which other flags can be added:

- `SQLITE_OPEN_READONLY`: open an existing database for reading only.
- `SQLITE_OPEN_READWRITE`: open an existing database for reading and writing.
- `SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE`: open for reading and writing, and create the file if it is missing. This is the default.

Flags marked "VFS only" are used inside of SQLite and must not be passed to `open`.

## Example

```NVGT
#pragma console
#pragma plugin nvgt_sqlite
#include "sqlite3constants.nvgt"

void main() {
	sqlite3 db;
	// Without SQLITE_OPEN_CREATE, a missing file is an error.
	if (db.open("missing.db", SQLITE_OPEN_READONLY) != SQLITE_OK) println("Error: " + db.get_last_error_text());
	if (db.open("game_data.db", SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE) == SQLITE_OK) println("The database is open.");
	db.close();
	file_delete("game_data.db");
}
```
