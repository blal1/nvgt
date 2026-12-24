# pack_open_mode
Flags for the second version of `sqlite_pack::open()`. Combine them with the `|` operator.

* SQLITE_PACK_OPEN_MODE_READ_ONLY: open the pack for reading.
* SQLITE_PACK_OPEN_MODE_READ_WRITE: open the pack for reading and writing.
* SQLITE_PACK_OPEN_MODE_CREATE: create the pack if it doesn't exist. Use this together with SQLITE_PACK_OPEN_MODE_READ_WRITE.
* SQLITE_PACK_OPEN_MODE_URI: the filename may be a URI.
* SQLITE_PACK_OPEN_MODE_MEMORY: open the database in memory.
* SQLITE_PACK_OPEN_MODE_NO_MUTEX: SQLite doesn't protect the connection, so it must not be used by several threads at the same time.
* SQLITE_PACK_OPEN_MODE_FULL_MUTEX: SQLite protects the connection, so that several threads can use it.
* SQLITE_PACK_OPEN_MODE_SHARED_CACHE: share the cache with other connections to the same file.
* SQLITE_PACK_OPEN_MODE_PRIVATE_CACHE: don't share the cache.
* SQLITE_PACK_OPEN_MODE_NO_FOLLOW: the filename must not be a symbolic link.

## Remarks:
You must give either the read only or the read write flag. The others are passed on to SQLite, whose documentation of `sqlite3_open_v2` describes them in detail. Most programs never need them.
